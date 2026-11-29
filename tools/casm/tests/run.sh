#!/usr/bin/env bash
# casm test runner — checks asm emission and discover rewrite against expected fixtures.
# Usage: bash tools/casm/tests/run.sh
set -eu

CASM_DIR="$(cd "$(dirname "$0")/.." && pwd)"
FIX="$CASM_DIR/tests/fixtures"
NODE="node --experimental-strip-types"
CASM="$NODE $CASM_DIR/casm.ts"
PASS=0; FAIL=0

check() {
  local name="$1"; local expected="$2"; local actual_file="$3"
  if diff -u --strip-trailing-cr "$expected" "$actual_file" >/dev/null 2>&1; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s\n" "$name"
    diff -u --strip-trailing-cr "$expected" "$actual_file" || true
    FAIL=$((FAIL + 1))
  fi
}

run_asm() {
  local name="$1"; local expected="$2"; shift 2
  local tmp; tmp=$(mktemp)
  $CASM "$@" --asm "$tmp" --no-artifacts -o /dev/null 2>/dev/null || true
  check "$name" "$expected" "$tmp"
  rm -f "$tmp"
}

echo "=== casm tests ==="

# 01 — func: prologue/epilogue, params, locals
run_asm "01_func" "$FIX/01_func.expected.asm" \
  "$FIX/01_func.casm"

# 02 — call: inline arg form, push order, dest capture
run_asm "02_call" "$FIX/02_call.expected.asm" \
  "$FIX/02_call.casm"

# 03 — call-named: symbolic name resolved across files
run_asm "03_call_named" "$FIX/03_call_named.expected.asm" \
  "$FIX/01_func.casm" "$FIX/03_call_named.casm"

# 04 — while / do-while loop structure
run_asm "04_while" "$FIX/04_while.expected.asm" \
  "$FIX/04_while.casm"

# 05 — arr-read / arr-write / zeroext
run_asm "05_arr" "$FIX/05_arr.expected.asm" \
  "$FIX/05_arr.casm"

# 06 — hl-op metadata scope records artifacts
run_artifact() {
  local name="$1"; local fixture="$2"
  local dir; dir=$(mktemp -d)
  $CASM "$fixture" --artifacts "$dir" --no-assemble -o /dev/null >/dev/null 2>/dev/null || true
  if node -e 'const fs=require("fs"); const idx=JSON.parse(fs.readFileSync(process.argv[1],"utf8")); const op=(idx["hl-op"]||[])[0]; process.exit(op && op.name==="test.scope" && op.stage==="metadata-body-unchanged" ? 0 : 1)' "$dir/index.json"; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s (missing hl-op artifact)\n" "$name"
    FAIL=$((FAIL + 1))
  fi
  rm -rf "$dir"
}

run_artifact "06_hl_op_artifact" "$FIX/06_hl_op.casm"

run_semantic_artifact() {
  local name="$1"; local fixture="$2"
  local dir; dir=$(mktemp -d)
  $CASM "$fixture" --artifacts "$dir" --no-assemble -o /dev/null >/dev/null 2>/dev/null || true
  if node -e '
    const fs=require("fs");
    const idx=JSON.parse(fs.readFileSync(process.argv[1],"utf8"));
    const sem=idx["casm-semantic"]||[];
    const call=sem.find(x => x.tag==="borland-call" && x.name==="test.call");
    const mem=sem.find(x => x.tag==="memory-contract" && x.parent==="test.semantic.scope");
    process.exit(call && call.fields.cleanup==="caller" && mem ? 0 : 1)
  ' "$dir/index.json"; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s (missing semantic artifacts)\n" "$name"
    FAIL=$((FAIL + 1))
  fi
  rm -rf "$dir"
}

run_semantic_artifact "07_semantic_artifact" "$FIX/07_semantic.casm"

# 07 — roundtrip: two fixture files produce identical binary
run_bin_cmp() {
  local name="$1"; local file_a="$2"; local file_b="$3"; shift 3
  local bin_a; bin_a=$(mktemp); local bin_b; bin_b=$(mktemp)
  local ok=1
  $CASM "$file_a" "$@" --no-artifacts -o "$bin_a" 2>/dev/null || ok=0
  $CASM "$file_b" "$@" --no-artifacts -o "$bin_b" 2>/dev/null || ok=0
  if [ "$ok" -eq 1 ] && cmp -s "$bin_a" "$bin_b"; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s (binaries differ)\n" "$name"
    FAIL=$((FAIL + 1))
  fi
  rm -f "$bin_a" "$bin_b"
}

run_bin_cmp "06_hl_op_roundtrip" \
  "$FIX/06_hl_op.casm" "$FIX/06_hl_op.raw.casm"

run_bin_cmp "07_semantic_roundtrip" \
  "$FIX/07_semantic.casm" "$FIX/07_semantic.raw.casm"

run_bin_cmp "08_borland_ops_roundtrip" \
  "$FIX/08_borland_ops.casm" "$FIX/08_borland_ops.raw.casm"

run_bin_cmp "09_patterns_roundtrip" \
  "$FIX/09_patterns.casm" "$FIX/09_patterns.raw.casm"

# 10 — artifact indexing visits included and standalone files only once
run_unique_input_artifacts() {
  local dir; dir=$(mktemp -d)
  local ok=1
  $CASM "$FIX/10_include_root.casm" "$FIX/10_include_nested.casm" \
    "$FIX/06_hl_op.casm" "$FIX/./06_hl_op.casm" "$FIX/07_semantic.casm" \
    --no-assemble --unique-inputs --artifacts "$dir" -o /dev/null \
    >/dev/null 2>&1 || ok=0
  if [ "$ok" -eq 1 ] && node -e '
    const fs=require("fs");
    const idx=JSON.parse(fs.readFileSync(process.argv[1],"utf8"));
    const names=(idx["hl-op"]||[]).map(op => op.name).sort();
    process.exit(JSON.stringify(names)==="[\"test.scope\",\"test.semantic.scope\"]" && (idx["casm-semantic"]||[]).length===3 ? 0 : 1)
  ' "$dir/index.json"; then
    printf "  PASS 10_unique_input_artifacts\n"
    PASS=$((PASS + 1))
  else
    printf "  FAIL 10_unique_input_artifacts\n"
    FAIL=$((FAIL + 1))
  fi
  # Binary assembly must continue to emit repeated includes.
  printf 'db 0xAA\n' > "$dir/bytes.casm"
  printf '<include>bytes.casm</include>\n<include>bytes.casm</include>\n' > "$dir/root.casm"
  if $CASM "$dir/root.casm" --no-artifacts -o "$dir/out.bin" >/dev/null 2>&1 &&
    node -e 'const b=require("fs").readFileSync(process.argv[1]); process.exit(b.toString("hex")==="aaaa" ? 0 : 1)' "$dir/out.bin" &&
    ! $CASM "$dir/root.casm" --no-artifacts --unique-inputs -o "$dir/out.bin" >/dev/null 2>&1; then
    printf "  PASS 10_repeated_include_binary\n"
    PASS=$((PASS + 1))
  else
    printf "  FAIL 10_repeated_include_binary\n"
    FAIL=$((FAIL + 1))
  fi
  rm -rf "$dir"
}

run_unique_input_artifacts

# 11–12 — inline C is lowered into bytes, not merely stored as metadata.
run_bin_cmp "11_inline_c_roundtrip" \
  "$FIX/11_inline_c.casm" "$FIX/11_inline_c.raw.casm"

run_bin_cmp "12_inline_c_extensions_roundtrip" \
  "$FIX/12_inline_c_extensions.casm" "$FIX/12_inline_c_extensions.raw.casm"

run_bin_cmp "13_inline_c_arrays_roundtrip" \
  "$FIX/13_inline_c_arrays.casm" "$FIX/13_inline_c_arrays.raw.casm"

run_bin_cmp "14_inline_c_loop_roundtrip" \
  "$FIX/14_inline_c_loop.casm" "$FIX/14_inline_c_loop.raw.casm"

run_bin_cmp "15_inline_c_profile_roundtrip" \
  "$FIX/15_inline_c_profile.casm" "$FIX/15_inline_c_profile.raw.casm"

run_bin_cmp "16_inline_c_lvalues_roundtrip" \
  "$FIX/16_inline_c_lvalues.casm" "$FIX/16_inline_c_lvalues.raw.casm"

run_bin_cmp "17_inline_c_byte_abi_roundtrip" \
  "$FIX/17_inline_c_byte_abi.casm" "$FIX/17_inline_c_byte_abi.raw.casm"

run_bin_cmp "18_inline_c_control_roundtrip" \
  "$FIX/18_inline_c_control.casm" "$FIX/18_inline_c_control.raw.casm"

run_bin_cmp "19_inline_c_switch_roundtrip" \
  "$FIX/19_inline_c_switch.casm" "$FIX/19_inline_c_switch.raw.casm"

run_bin_cmp "20_inline_c_addresses_roundtrip" \
  "$FIX/20_inline_c_addresses.casm" "$FIX/20_inline_c_addresses.raw.casm"

run_bin_cmp "21_inline_c_head_switch_roundtrip" \
  "$FIX/21_inline_c_head_switch.casm" "$FIX/21_inline_c_head_switch.raw.casm"

run_bin_cmp "22_inline_c_expression_planning_roundtrip" \
  "$FIX/22_inline_c_expression_planning.casm" "$FIX/22_inline_c_expression_planning.raw.casm"

run_bin_cmp "23_inline_c_truth_roundtrip" \
  "$FIX/23_inline_c_truth.casm" "$FIX/23_inline_c_truth.raw.casm"

run_bin_cmp "24_inline_c_grouped_truth_roundtrip" \
  "$FIX/24_inline_c_grouped_truth.casm" "$FIX/24_inline_c_grouped_truth.raw.casm"

# Standalone Python and TypeScript suites use isolated temporary outputs.
# Queue independent checks, keeping their logs and result order deterministic.
# CASM_TEST_JOBS=1 restores sequential execution for debugging.
JOBS=${CASM_TEST_JOBS:-6}
case "$JOBS" in
  ''|*[!0-9]*|0) echo "CASM_TEST_JOBS must be a positive integer" >&2; exit 2 ;;
esac
if [ "$JOBS" -lt 1 ] || [ "$JOBS" -gt 64 ]; then
  echo "CASM_TEST_JOBS must be between 1 and 64" >&2; exit 2
fi
LOG_DIR=$(mktemp -d)
trap 'rm -rf "$LOG_DIR"' EXIT
CHECK_PIDS=()
CHECK_NAMES=()
CHECK_LOGS=()
CHECK_COUNT=0
CHECK_HEAD=0
collect_check() {
  local slot=$CHECK_HEAD status=0
  wait "${CHECK_PIDS[$slot]}" || status=$?
  cat "${CHECK_LOGS[$slot]}"
  if [ "$status" -eq 0 ]; then
    printf "  PASS %s\n" "${CHECK_NAMES[$slot]}"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s (exit %s)\n" "${CHECK_NAMES[$slot]}" "$status"
    FAIL=$((FAIL + 1))
  fi
  CHECK_HEAD=$((CHECK_HEAD + 1))
}
queue_check() {
  local name="$1"; shift
  local slot=$CHECK_COUNT log="$LOG_DIR/$CHECK_COUNT.log"
  "$@" > "$log" 2>&1 &
  CHECK_PIDS[$slot]=$!
  CHECK_NAMES[$slot]=$name
  CHECK_LOGS[$slot]=$log
  CHECK_COUNT=$((CHECK_COUNT + 1))
  if [ "$((CHECK_COUNT - CHECK_HEAD))" -ge "$JOBS" ]; then collect_check; fi
}
run_python_check() { local name="$1"; local script="$2"; queue_check "$name" python3 "$CASM_DIR/tests/$script"; }
run_node_check() { local name="$1"; local script="$2"; queue_check "$name" $NODE "$CASM_DIR/tests/$script"; }

run_python_check "15_inline_c_contract" "test_inline_c_contract.py"
run_python_check "16_inline_c_native" "test_inline_c_native.py"
run_python_check "17_inline_c_map_wave" "test_inline_c_map_wave.py"
run_python_check "18_inline_c_economy_wave" "test_inline_c_economy_wave.py"
run_python_check "19_inline_c_unit_wave2" "test_inline_c_unit_wave2.py"
run_python_check "20_inline_c_ui_wave" "test_inline_c_ui_wave.py"
run_python_check "21_stack_layout" "test_stack_layout.py"
run_python_check "22_inline_c_display_wave" "test_inline_c_display_wave.py"
run_python_check "23_inline_c_enums" "test_inline_c_enums.py"
run_python_check "24_inline_c_construction" "test_inline_c_construction.py"
run_python_check "25_inline_c_unit_create" "test_inline_c_unit_create.py"
run_python_check "26_inline_c_slot_limits" "test_inline_c_slot_limits.py"
run_python_check "27_inline_c_viewport_scroll" "test_inline_c_viewport_scroll.py"
run_python_check "28_inline_c_music_dispatch" "test_inline_c_music_dispatch.py"
run_python_check "29_inline_c_unit_capability" "test_inline_c_unit_capability.py"
run_python_check "30_inline_c_mixed_visibility" "test_inline_c_mixed_visibility.py"
run_python_check "31_inline_c_exploration" "test_inline_c_exploration.py"
run_python_check "geometry_native" "test_inline_c_geometry.py"
run_python_check "generic_leaf_native" "test_inline_c_generic_leaf.py"
run_python_check "generic_contracts_native" "test_inline_c_generic_contracts.py"
run_python_check "stack_array_decay_native" "test_array_decay_native.py"
run_python_check "format_wrappers_native" "test_inline_c_format_wrappers.py"
run_python_check "path_wrappers_native" "test_inline_c_path_wrappers.py"
run_python_check "relocated_address_inline" "test_inline_c_relocated_address.py"
run_python_check "relocated_segment_native" "test_inline_c_relocatable_segment_native.py"
run_python_check "fixed_far_read_native" "test_fixed_far_read_native.py"
run_python_check "colony_isolation_native" "test_inline_c_colony_isolation.py"
run_python_check "split_far_pointer_native" "test_split_far_pointer_native.py"
run_python_check "split_far_offset_native" "test_split_far_offset_native.py"
run_python_check "numeric_formatter" "test_inline_c_numeric_format.py"
run_python_check "input_poll_native" "test_inline_c_input_poll.py"
run_python_check "pit_control_native" "test_inline_c_pit_control.py"
run_python_check "fixture_support" "test_fixture_support.py"
run_node_check "generic_control_flow" "test_c_flow.ts"
run_node_check "target_c_types" "test_c_types.ts"
run_node_check "generic_for_parse" "test_c_for_parse.ts"
run_node_check "generic_wide_local" "test_c_wide_local.ts"
run_python_check "inline_for" "test_inline_c_for.py"
run_python_check "wide_local_native" "test_wide_local_native.py"
run_python_check "huge_memory_copy_native" "test_huge_memory_copy_native.py"
run_python_check "ascii_case_native" "test_ascii_case_native.py"
run_python_check "generic_quad_inline" "test_inline_c_generic_quad.py"
run_python_check "generic_queue_inline" "test_inline_c_generic_queue.py"
run_node_check "generic_pointer_syntax" "test_c_pointer_syntax.ts"
run_node_check "generic_wide_parameter" "test_c_wide_parameter.ts"
run_node_check "generic_near_struct_field" "test_c_near_struct_field.ts"
run_python_check "wide_parameter_native" "test_wide_parameter_native.py"
run_python_check "near_struct_field_native" "test_near_struct_field_native.py"
run_python_check "far_memory_copy_native" "test_far_memory_copy_native.py"
run_python_check "near_byte_copy_native" "test_near_byte_copy_native.py"
run_python_check "string_copy_native" "test_string_copy_native.py"
run_python_check "byte_lexical_compare_native" "test_byte_lexical_compare_native.py"
run_node_check "frame_validation" "test_c_frame_validation.ts"
run_node_check "generic_sparse_switch" "test_c_sparse_switch.ts"
run_node_check "typed_effective_address" "test_c_effective_address.ts"
run_node_check "generic_array_decay" "test_c_array_decay.ts"
run_node_check "generic_split_far_pointer" "test_c_split_far_pointer.ts"
run_node_check "generic_relocated_return" "test_c_relocatable_segment_return.ts"
run_node_check "segmented_ir" "test_segmented_ir.ts"
run_node_check "generic_far_pointer" "test_c_far_pointer.ts"
run_node_check "far_pointer_abi" "test_c_far_abi.ts"
run_node_check "generic_far_return" "test_c_far_return.ts"
run_node_check "far_return_metadata" "test_c_far_return_metadata.ts"
run_python_check "native_conditions" "test_inline_c_conditions.py"
run_python_check "condition_artifacts" "test_inline_c_condition_artifacts.py"
run_python_check "condition_rejections" "test_inline_c_condition_rejections.py"

run_node_check "far_parameter_cache" "test_c_far_parameter_cache.ts"
run_python_check "far_parameter_cache_native" "test_far_parameter_cache_native.py"
run_python_check "file_forward_inline" "test_inline_c_file_forward.py"

run_python_check "hardware_fragments" "test_inline_c_hardware_fragments.py"

run_python_check "bounded_byte_compare_native" "test_bounded_byte_compare_native.py"
run_python_check "string_append_native" "test_string_append_native.py"
run_python_check "stream_word_forward" "test_inline_c_stream_word_forward.py"


run_python_check "wide_result_store_native" "test_wide_result_store_native.py"
run_python_check "stream_field_effects" "test_inline_c_stream_field_effects.py"

run_python_check "near_pointer_field_update_native" "test_near_pointer_field_update_native.py"

run_python_check "frame_prologue_inline" "test_inline_c_frame_prologue.py"

run_python_check "generated_frame_artifacts" "test_generated_frame_artifacts.py"
run_python_check "atomic_effects_native" "test_atomic_effects_native.py"
run_python_check "shared_call_tail_native" "test_shared_call_tail_native.py"
run_python_check "stream_read_seek_effects" "test_inline_c_stream_read_seek_effects.py"

run_python_check "stream_buffer_forward" "test_inline_c_stream_buffer_forward.py"

run_python_check "wide_result_native" "test_wide_result_native.py"


run_python_check "byte_lane_native" "test_byte_lane_native.py"
run_python_check "inline_c_stream_open_config_effects" "test_inline_c_stream_open_config_effects.py"
run_node_check "c_near_pointer_vector_types" "test_c_near_pointer_vector_types.ts"
run_python_check "inline_c_timer_mouse_islands" "test_inline_c_timer_mouse_islands.py"
run_python_check "runtime_huge_memory_copy_native" "test_runtime_huge_memory_copy_native.py"
run_python_check "near_pointer_vector_native" "test_near_pointer_vector_native.py"
run_python_check "wide_cast_update_native" "test_wide_cast_update_native.py"
run_python_check "inline_c_palette_control_effects" "test_inline_c_palette_control_effects.py"
run_python_check "inline_c_getc_field_effects" "test_inline_c_getc_field_effects.py"
run_python_check "inline_c_whitespace_utilities" "test_inline_c_whitespace_utilities.py"
run_python_check "inline_c_stream_write_close_effects" "test_inline_c_stream_write_close_effects.py"
run_python_check "ascii_byte_compare_native" "test_ascii_byte_compare_native.py"

run_python_check "wide_signed_status_native" "test_wide_signed_status_native.py"


run_node_check "c_region_assembler" "test_c_region_assembler.ts"
run_python_check "code_region_context" "test_code_region_context.py"
run_python_check "inline_c_code_region" "test_inline_c_code_region.py"
run_python_check "generic_runtime_segment_regions" "test_generic_runtime_segment_regions.py"
run_python_check "inline_c_crt_literal_regions" "test_inline_c_crt_literal_regions.py"
run_python_check "inline_c_xms_literal_regions" "test_inline_c_xms_literal_regions.py"
run_python_check "inline_c_runtime_region_effects" "test_inline_c_runtime_region_effects.py"
run_python_check "wide_counter_shift_native" "test_wide_counter_shift_native.py"

run_python_check "inline_c_segment_rmw" "test_inline_c_segment_rmw.py"
run_python_check "inline_c_file_open_close_effects" "test_inline_c_file_open_close_effects.py"
run_python_check "inline_c_auto_literal_regions" "test_inline_c_auto_literal_regions.py"

run_node_check "c_wide_ds_counter_alias" "test_c_wide_ds_counter_alias.ts"
run_python_check "inline_c_code_region_registers" "test_inline_c_code_region_registers.py"
run_python_check "inline_c_crt_register_regions" "test_inline_c_crt_register_regions.py"
run_python_check "inline_c_xms_irq_local_regions" "test_inline_c_xms_irq_local_regions.py"
run_python_check "inline_c_xms_register_regions" "test_inline_c_xms_register_regions.py"
run_python_check "interrupt_local_rmw_native" "test_interrupt_local_rmw_native.py"
run_python_check "wide_ds_counter_alias_native" "test_wide_ds_counter_alias_native.py"
run_python_check "inline_c_auto_register_regions" "test_inline_c_auto_register_regions.py"
run_python_check "region_stack_native" "test_region_stack_native.py"
run_python_check "inline_c_region_control" "test_inline_c_region_control.py"
run_python_check "region_if_native" "test_region_if_native.py"
run_python_check "inline_c_runtime_condition_regions" "test_inline_c_runtime_condition_regions.py"
run_python_check "inline_c_runtime_loop_region" "test_inline_c_runtime_loop_region.py"
run_python_check "region_alu_native" "test_region_alu_native.py"
run_python_check "inline_c_runtime_alu_regions" "test_inline_c_runtime_alu_regions.py"
run_python_check "crt_transfer_native" "test_crt_transfer_native.py"
run_python_check "inline_c_copy_huge_memory_block" "test_inline_c_copy_huge_memory_block.py"
run_python_check "inline_c_dos_abi_file_effects" "test_inline_c_dos_abi_file_effects.py"
run_python_check "inline_c_environment_startup_effects" "test_inline_c_environment_startup_effects.py"
run_python_check "inline_c_hardware_revisit" "test_inline_c_hardware_revisit.py"
run_python_check "inline_c_stream_open_call" "test_inline_c_stream_open_call.py"
run_python_check "numeric_exit_fragments_native" "test_numeric_exit_fragments_native.py"
run_python_check "timer_slots_recovery_native" "test_timer_slots_recovery_native.py"
run_python_check "unsigned_word_math_native" "test_unsigned_word_math_native.py"
run_python_check "struct_pair_native" "test_struct_pair_native.py"
run_node_check "c_struct_pair_return_metadata" "test_c_struct_pair_return_metadata.ts"
run_node_check "c_struct_pair_parse" "test_c_struct_pair_parse.ts"
run_node_check "c_region_wide_shift" "test_c_region_wide_shift.ts"
run_python_check "inline_c_fwrite_product" "test_inline_c_fwrite_product.py"
run_node_check "c_strided_huge_copy" "test_c_strided_huge_copy.ts"
run_python_check "inline_c_strided_huge_copy_routines" "test_inline_c_strided_huge_copy_routines.py"
run_python_check "parallel_struct_array_native" "test_parallel_struct_array_native.py"
run_python_check "wide_indexed_array_native" "test_wide_indexed_array_native.py"
run_python_check "inline_c_stream_flush_check" "test_inline_c_stream_flush_check.py"
run_python_check "preserved_call_arguments_native" "test_preserved_call_arguments_native.py"
run_python_check "wide_mixed_add_compare_native" "test_wide_mixed_add_compare_native.py"
run_node_check "c_raw_wide_consumer" "test_c_raw_wide_consumer.ts"
run_python_check "inline_c_dispatch_initialization" "test_inline_c_dispatch_initialization.py"
run_python_check "append_padded_int_native" "test_append_padded_int_native.py"
run_node_check "c_raw_bx_cache" "test_c_raw_bx_cache.ts"
run_node_check "c_raw_goto_targets" "test_c_raw_goto_targets.ts"
run_node_check "c_region_wide_registers" "test_c_region_wide_registers.ts"
run_python_check "inline_c_code_region_wide_registers" "test_inline_c_code_region_wide_registers.py"
run_python_check "unsigned_word_division_native" "test_unsigned_word_division_native.py"
run_node_check "c_character_literals" "test_c_character_literals.ts"
run_node_check "c_dos_argv_copy" "test_c_dos_argv_copy.ts"
run_node_check "c_dos_argv_count" "test_c_dos_argv_count.ts"
run_node_check "c_far_buffer_forwarding" "test_c_far_buffer_forwarding.ts"
run_node_check "c_raw_scaled_index" "test_c_raw_scaled_index.ts"
run_node_check "c_wide_subtract_cap" "test_c_wide_subtract_cap.ts"
run_python_check "dos_argv_copy_native" "test_dos_argv_copy_native.py"
run_python_check "dos_argv_count_native" "test_dos_argv_count_native.py"
run_python_check "far_buffer_forwarding_native" "test_far_buffer_forwarding_native.py"
run_python_check "inline_c_crt_overlay_wide_regions" "test_inline_c_crt_overlay_wide_regions.py"
run_python_check "inline_c_crt_startup_stack_region" "test_inline_c_crt_startup_stack_region.py"
run_python_check "mixed_irq_scope_native" "test_mixed_irq_scope_native.py"
run_python_check "near_pointer_offset_argument_native" "test_near_pointer_offset_argument_native.py"
run_python_check "wide_subtract_cap_native" "test_wide_subtract_cap_native.py"
run_python_check "wide_word_pair_add_native" "test_wide_word_pair_add_native.py"
run_python_check "dos_interrupt_vectors_native" "test_dos_interrupt_vectors_native.py"
run_python_check "far_nul_table_scan_native" "test_far_nul_table_scan_native.py"
run_python_check "inline_c_build_path_tail" "test_inline_c_build_path_tail.py"
run_python_check "same_segment_far_cursor_native" "test_same_segment_far_cursor_native.py"
run_python_check "wide_narrow_arithmetic_native" "test_wide_narrow_arithmetic_native.py"
run_python_check "dos_environment_scan_native" "test_dos_environment_scan_native.py"
run_python_check "split_word_normalize_native" "test_split_word_normalize_native.py"
run_python_check "bounded_delimiter_copy_native" "test_bounded_delimiter_copy_native.py"
run_node_check "c_bounded_delimiter_copy" "test_c_bounded_delimiter_copy.ts"
run_python_check "inline_c_crt_startup_bss_regions" "test_inline_c_crt_startup_bss_regions.py"
run_python_check "same_segment_far_cursor_adapter_native" "test_same_segment_far_cursor_adapter_native.py"
run_node_check "c_raw_flags_consumer" "test_c_raw_flags_consumer.ts"
run_node_check "c_integer_constant" "test_c_integer_constant.ts"
run_node_check "c_typed_literal_parse" "test_c_typed_literal_parse.ts"
run_python_check "inline_c_region_typed_constants" "test_inline_c_region_typed_constants.py"
run_node_check "source_overlay" "test_source_overlay.ts"
run_python_check "casm_gap_report" "test_casm_gap_report.py"
run_node_check "v2_hints_and_frontend" "test_v2_hints_and_frontend.ts"
run_node_check "v2_verify" "test_v2_verify.ts"
run_node_check "v2_e2e" "test_v2_e2e.ts"
run_node_check "v2_observed_isa_compat" "test_v2_observed_isa_compat.ts"
run_node_check "v2_full_c89" "test_v2_full_c89.ts"
run_node_check "v2_casm_integration" "test_v2_casm_integration.ts"
run_node_check "v2_fragment" "test_v2_fragment.ts"
run_node_check "v2_func_fragment" "test_v2_func_fragment.ts"
run_node_check "v2_crt_string_ops" "test_v2_crt_string_ops.ts"
run_node_check "v2_sprint7_arithmetic" "test_v2_sprint7_arithmetic.ts"
run_node_check "v2_sprint7_calls" "test_v2_sprint7_calls.ts"
run_node_check "v2_sprint7_partial_verify" "test_v2_sprint7_partial_verify.ts"
run_node_check "v2_sprint8_calls" "test_v2_sprint8_calls.ts"
run_node_check "v2_sprint8_arithmetic" "test_v2_sprint8_arithmetic.ts"
run_node_check "v2_sprint8_segments" "test_v2_sprint8_segments.ts"
run_node_check "v2_sprint8_verify" "test_v2_sprint8_verify.ts"
run_node_check "v2_sprint9_casm" "test_v2_sprint9_casm.ts"
run_node_check "v2_sprint9_frontend" "test_v2_sprint9_frontend.ts"
run_node_check "v2_sprint9_whole" "test_v2_sprint9_whole.ts"
run_node_check "v2_sprint9_fragments" "test_v2_sprint9_fragments.ts"
run_node_check "v2_sprint9_verify" "test_v2_sprint9_verify.ts"
run_node_check "v2_sprint9_sim" "test_v2_sprint9_sim.ts"
run_node_check "v2_byte_rmw_and_far_fold" "test_v2_byte_rmw_and_far_fold.ts"
run_node_check "v2_ovl29_features" "test_v2_ovl29_features.ts"
run_node_check "v2_ovl11_features" "test_v2_ovl11_features.ts"
run_node_check "v2_ovl27_features" "test_v2_ovl27_features.ts"
run_node_check "v2_audit_backend_lir_alloc" "test_v2_audit_backend_lir_alloc.ts"
run_node_check "v2_audit_backend_select" "test_v2_audit_backend_select.ts"
run_node_check "v2_audit_verify_emit" "test_v2_audit_verify_emit.ts"
run_node_check "v2_audit_frontend_bridge" "test_v2_audit_frontend_bridge.ts"
run_node_check "v2_codegen_calls" "test_v2_codegen_calls.ts"
run_node_check "v2_codegen_idioms" "test_v2_codegen_idioms.ts"
run_node_check "v2_inline_and_headers" "test_v2_inline_and_headers.ts"
run_node_check "c_surface" "test_c_surface.ts"
while [ "$CHECK_HEAD" -lt "$CHECK_COUNT" ]; do collect_check; done

echo ""
printf "  %d passed, %d failed\n" "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ] || exit 1
