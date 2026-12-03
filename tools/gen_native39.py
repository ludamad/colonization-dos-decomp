#!/usr/bin/env python3
"""Generate clean zero-source-rewrite linker tables & ABI-safe adapters for
linking ALL 37 real decompiled 1994 modules (seg000..seg005 + ovl_01..ovl_31,
excluding seg006/seg007 RTLink overlay swapper) directly onto 1 MiB virtual
DOS RAM (g_dos_ram).

Zero canonical files in src/resident/ or src/overlays/ are modified.
Zero binary executable files (VICEROY.EXE) are required at build time.

Outputs in out/native39/:
  - gen_ds_layout.S      : 1 MiB _g_dos_ram + _g_dos_ds + exact .set DS aliases
                           + shared 8-byte host pointer slots per DS address
  - gen_host_globals.c   : C storage for non-DOS-stride / pointer-bearing structs
                           and register-ABI bridges, plus hydration helper
  - gen_thunk_dispatch.S : exact .set aliases for ABI-identical cross-module calls
  - gen_thunk_adapters.c : type-safe C adapters for _words (off,seg)->far*,
                           near_off<->ptr, I32<->(lo,hi), and reg-ABI bridges
  - gen_unmapped_stubs.c : loud diagnostic traps for any remaining unmapped funcs
"""

import glob
import os
import platform
import re
import shlex
import subprocess
import sys

DECOMP_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
COLONIZE_ROOT = os.environ.get("COLONIZE_ROOT") or os.path.abspath(os.path.join(DECOMP_ROOT, "..", "colonize"))
if not os.path.isdir(os.path.join(COLONIZE_ROOT, "src")):
    _home_col = os.path.expanduser("~/sources/colonize")
    if os.path.isdir(os.path.join(_home_col, "src")):
        COLONIZE_ROOT = _home_col
WASM_MODE = "--wasm" in sys.argv
OUT_DIR = os.path.join(DECOMP_ROOT, "out", "native39_wasm" if WASM_MODE else "native39")
SYM_PREFIX = "" if WASM_MODE else ("_" if platform.system() == "Darwin" else "")

NON_DOS_LAYOUT_STRUCTS = {
    "CombatTerrainCost",
    "BuildingRecord",
    "UnitTypeTable",
    "CrtCachedBuffer",
    "HeapNearDescriptor",
    "Ov25Cursor",
    "Ovl10TextStyle",
    "Ovl10Dialog",
    "Ovl10Group",
    "Ovl10Item",
    "CrtStream",
}

KNOWN_DS_OFFSETS = {
    "Unit": 0x3144,
    "Player": 0x540E,
    "Tribe": 0x54EC,
    "NativeNation": 0x5AD6,
    "Colony": 0x5D46,
    "Nation": 0x8808,
    "UnitTypeProps": 0x5230,
    "colony_ship_type": 0x5AD8,
    "view_nation": 0x5396,
    "active_nation": 0x5394,
    "year": 0x538A,
    "turn": 0x538E,
    "tribe_count": 0x539A,
    "unit_count": 0x539C,
    "colony_count": 0x539E,
    "difficulty": 0x53A6,
    "map_size_x": 0x853A,
    "map_size_y": 0x853C,
    "NationDisplayLookup": 0x8CFA,
    "Ovl01UnitRow": 0x3144,
    "Ovl01UnitTypeDesc": 0x5230,
    "Ovl01ProfessionName": 0x8EA2,
    # Authoritative DS offsets where portable upper-half comments in seg003 drifted:
    "seg003_turn_display_word": 0x53C6,
    "seg003_unit_render_show_all": 0x53A2,
    "seg003_unit_render_view_nation": 0x5396,
    "seg003_save_write_mode": 0x2176,
    "seg003_save_read_mode": 0x2186,
}

# Explicit manual overrides for seg000/seg001/seg003 named external wrappers
# whose declarations omit @casm-stub addresses.
EXPLICIT_FUNC_MAP = {
    "seg000_blit_sprite_solid_color_ext": "blit_sprite_solid_color",
    "seg000_check_bounds_2d_ext": "check_bounds_2d",
    "seg000_check_viewport_scroll_ext": "check_viewport_scroll",
    "seg000_draw_sprite_clipped_ext": "draw_sprite_clipped",
    "seg000_draw_sprite_scaled_ext": "draw_sprite_scaled",
    "seg000_get_2d_table_word_ext": "get_2d_table_word",
    "seg000_get_colony_flag_bit_ext": "get_colony_flag_bit",
    "seg000_hit_test_rect_ext": "check_rect_contains_cursor",
    "seg000_init_mouse_driver_ext": "init_mouse_driver",
    "seg000_scale_sprite_entry_ext": "scale_sprite_entry",
    "get_tile_data": "screen_read_a",
    "get_tile_flags": "screen_read_b",
    "seg001_check_game_time": "check_game_time",
    "seg003_ovl21_display_screen": "ovl10_draw_menu_bar",
    "seg003_ovl21_refresh_tile": "refresh_units_in_rectangle",
    "seg003_ovl21_toggle_cursor": "refresh_active_unit",
    "center_minimap_trampoline": "center_minimap_on_cursor",
    "ovl21_draw_minimap_contents_trampoline": "update_minimap_full",
    "rectangle_update_trampoline": "update_minimap_rectangle",
    "sample_sprite_color_trampoline": "sample_sprite_color",
    "sample_tile_color_trampoline": "sample_tile_color",
    "startup_call_0d1d_08f6_1_result": "crt_atol",
    "startup_prepare_turn": "far_call_overlay_stub",
    "refresh_viewport_overlay": "status_panel_footer",
    "draw_viewport_cursor_overlay": "update_minimap_dirty_region",
    "check_viewport_bounds_far": "check_bounds_2d",
    "get_nation_unit_type_simple": "get_player_status",
    "update_recruited_unit_location": "delete_unit_from_array",
    "seg001_append_formatted_text_id": "call_chain_0062_11B4",
    "seg001_display_wrapped_text": "display_wrapped_text",
    "ov25_option_delimiter": "ov25_scan_option_delimiter",
    "seg002_indoor_production_code": "cargo_type_jump_dispatch",
    "seg002_map_tile_lookup": "dispatch_key_code",
    "seg002_report_error": "run_game_dialog",
    "ov25_validate_area_local": "ov25_validate_map_area",
    "ov25_slot_type_from_word": "seg005_runtime_lookup_slot_type",
}

HOST_ONLY_DATA = {
    "g_dos_ram",
    "seg001_map_layer_a",
    "seg001_map_layer_b",
    "seg001_map_layer_c",
    "seg001_map_layer_d",
    "BuildingRecord",
    "UnitTypeTable",
    "seg001_combat_terrain_cost",
    "seg001_reg_ax",
    "seg001_reg_bx",
    "seg001_reg_cx",
    "seg001_reg_dx",
    "seg003_reg_ax",
    "seg003_reg_bx",
    "seg003_reg_cx",
    "seg003_reg_dx",
    "seg003_reg_descriptor",
    "seg003_reg_stream",
    "seg003_reg_text",
}

LIBC_SYMBOLS = {
    "bzero", "memset", "memcpy", "memmove", "strlen", "strcpy", "strcmp",
    "chkstk_darwin", "__chkstk_darwin", "memset_pattern16",
    "stack_chk_fail", "_stack_chk_fail", "stack_chk_guard", "_stack_chk_guard",
}

# HAL-implemented functions (implemented in src/platform/dos_hal/)
HAL_OVERRIDE_FUNCS = {
    "seg003_bios_key_ready",
    "seg003_bios_read_key",
    "seg003_mouse_query_driver",
    "seg003_dos_open_readonly",
    "seg003_dos_rawread",
    "seg003_dos_close_handle",
    "seg003_dos_get_int_vector",
    "seg003_dos_set_int_vector",
    "seg003_chain_int08_handler",
    "seg003_chain_int24_handler",
    "seg003_vga_calc_pixel_addr",
    "seg003_blit_display_descriptor_to_vga",
    "seg003_crt_atoi",
    "seg003_crt_fgetc",
    "seg003_save_slot_delete_path",
    "seg003_write_save_record",
    "seg004_dos_close_int21",
    "seg004_dos_delete_int21",
    "seg004_dos_ioctl_get_devinfo",
    "seg004_dos_lseek_int21",
    "seg004_dos_read_int21",
    "seg004_dos_set_interrupt_vector",
    "seg004_dos_terminate",
    "seg004_dos_write_int21",
    "seg004_crt_initialize_stream_buffer",
    "seg004_crt_startup_alloc",
    "seg004_crt_free_buffer",
    "seg004_crt_signal_cleanup",
    "seg004_heap_available_bytes",
    "seg004_heap_scan_stats",
    "seg004_int_to_string_core",
    "crt_allocate_buffer",
    "crt_init_io",
    "check_key_pressed",
    "keyboard_buffer_has_key",
    "keyboard_queue_ready",
    "input_read_bios_ticks",
    "input_seed_ticks",
    "parse_dialog_integer",
    "route_name_count",
    "find_first_matching_file",
    "find_next_matching_file",
    "ovl28_dos_write_chunk",
    "sound_driver_tick",
    "process_music_tick",
    "seg000_music_release_driver_ext",
    "seg000_surface_pixel_ptr_ext",
    "seg000_render_font_string_ext",
    "seg000_measure_string_width_ext",
    "seg000_draw_sprite_clipped_ext",
    "seg000_draw_sprite_scaled_ext",
    "seg000_scale_sprite_entry_ext",
    "seg000_blit_sprite_solid_color_ext",
    "ovl21_copy_tile_16x16",
    "ovl21_copy_tile_16x16_masked",
    "ovl21_draw_sprite_clipped",
    "ovl21_blit_sprite_clipped",
    "ovl21_draw_sprite_scaled",
    "ovl21_blit_sprite_scaled",
    "ovl21_surface_pixel_address",
    "render_unit_at_pixel",
    "ovl21_render_colony_tile",
    "ov25_print_exit_value",
    "ovl20_puts",
    "seg000_print_prompt_ext",
    "ovl30_open_stream",
    "ovl30_open_stream_words",
    "ov06_load_father_sprite",
    "ov22_load_woodcut_sprite",
    "portrait_load_cached_resource",
    "report_load_score_sprite",
    "royal_load_sprite",
    "parse_binary_digits",
    "write_save_signature",
    "ov25_open_map_file",
    "ovl20_open_cache",
    "ovl24_open_formatted_filename",
    "ovl29_open_diagnostic_stream",
    "crt_dos_open",
    "ovl31_allocate_named_local",
    "ovl31_query_conventional_local",
    "ovl31_invoke_callback_local",
    "ovl28_open_stream",
    "ovl28_encode_or_decode",
    "ovl29_write_diagnostic",
    "ovl24_add_text_entry",
    "read_resource_token_string",
    "read_resource_line_string",
    "text_buffer_init_overlay",
    "text_buffer_release_overlay",
    "allocate_terrain_sprite_sheet",
    "ovl27_load_named_resource_local",
    "ovl27_resource_loader_local",
    "seg000_copy_vga_blit_ext",
    "ovl27_load_from_arena_entry",
    "format_copy_string_words",
    "format_join_path_words",
    "ovl30_load_segment",
    "opening_prepare",
    "tl_measure_buffer_ax",
    "ovl02_tier_thunk_08a4",
    "redraw_map_trampoline",
    "sprite_index_with_staged_flags",
    "render_unit_parts_y_first",
    "render_unit_parts_staged_flags",
    "read_save_signature",
    "crt_delete_dos_path",
    "format_report_population_counts",
    "ovl12_format_trade_line",
    "visit_sprintf_far",
    "ovl19_format_local_debug_message",
    "ovl19_format_coarse_debug_message",
    "ovl30_log_printf",
    "putenv_stack_check",
    "overlay_dispatch",
    "ovl29_read_stack_indicator",
    "seg000_cleanup_display_ext",
    "seg000_exec_wrapped_lines_ext",
}


def scan_objects(obj_paths):
    defined = set()
    defined_in = {}
    undef = set()
    nm_bin = "nm"
    if WASM_MODE:
        for cand in ("/opt/homebrew/opt/emscripten/libexec/llvm/bin/llvm-nm", "llvm-nm"):
            if os.path.exists(cand) or cand == "llvm-nm":
                nm_bin = cand
                break
    for o in obj_paths:
        base = os.path.basename(o)
        out = subprocess.check_output([nm_bin, "-g", o], text=True)
        for line in out.splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[0] == "U":
                sym = parts[1].lstrip("_") if not WASM_MODE else parts[1]
                if WASM_MODE and (sym.startswith("__") or sym == "memory"):
                    continue
                undef.add(sym)
            elif len(parts) == 3 and parts[1] in ("T", "D", "B", "S", "R", "C"):
                nm = parts[2].lstrip("_") if not WASM_MODE else parts[2]
                defined.add(nm)
                defined_in[nm] = base
    return defined, defined_in, sorted(undef - defined)


def parse_params(pstr):
    pstr = re.sub(r'/\*.*?\*/', '', pstr, flags=re.S).strip()
    if not pstr or pstr == "void":
        return []
    parts = [p.strip() for p in pstr.split(",") if p.strip()]
    out = []
    for p in parts:
        if '*' in p or '[' in p:
            if re.search(r'\b(?:__far|far)\b', p):
                out.append("PF")
            else:
                out.append("PN")
        elif re.search(r'\b(?:u?int32_t|long)\b', p):
            out.append("U32" if ("uint" in p or "unsigned" in p) else "I32")
        elif "uint8" in p or "unsigned char" in p:
            out.append("U8")
        elif "int8" in p or "signed char" in p:
            out.append("I8")
        elif "uint16" in p or "unsigned short" in p or "unsigned int" in p:
            out.append("U16")
        else:
            out.append("I16")
    return out


def parse_ret(rstr):
    rstr = re.sub(r'/\*.*?\*/', '', rstr, flags=re.S).strip()
    rstr = re.sub(r'\b(extern|static|inline|far|__far|near|__near|pascal|__pascal)\b', '', rstr).strip()
    if '*' in rstr:
        return "P"
    if rstr == "void":
        return "V"
    if "32" in rstr or "long" in rstr:
        return "U32" if ("uint" in rstr or "unsigned" in rstr) else "I32"
    if "uint8" in rstr or "unsigned char" in rstr:
        return "U8"
    if "int8" in rstr or "signed char" in rstr:
        return "I8"
    if "uint16" in rstr or "unsigned short" in rstr:
        return "U16"
    return "I16"


def find_struct_pointer_types(files):
    bad = set(NON_DOS_LAYOUT_STRUCTS)
    for p in files:
        txt = re.sub(r'/\*.*?\*/', '', open(p, errors="replace").read(), flags=re.S)
        for m in re.finditer(r'struct\s+([A-Za-z0-9_]+)\s*\{([^}]*)\}\s*;', txt, re.S):
            if '*' in m.group(2):
                bad.add(m.group(1))
    return bad


def strip_inactive_casm_ifdefs(txt):
    """Drop inactive #ifdef __CASM__ branches (keeping #ifndef __CASM__ / #else)."""
    out = []
    # Stack entries: (is_casm_guard, in_else, keep_branch)
    stack = []
    for line in txt.splitlines(keepends=True):
        s = line.strip()
        if s.startswith("#"):
            if re.match(r'^#\s*ifdef\s+__CASM__\b', s) or re.match(r'^#\s*if\s+defined\s*\(\s*__CASM__\s*\)', s):
                parent_keep = all(x[2] for x in stack)
                stack.append([True, False, False and parent_keep])
                out.append("\n")
                continue
            elif re.match(r'^#\s*ifndef\s+__CASM__\b', s) or re.match(r'^#\s*if\s*!\s*defined\s*\(\s*__CASM__\s*\)', s):
                parent_keep = all(x[2] for x in stack)
                stack.append([True, False, True and parent_keep])
                out.append("\n")
                continue
            elif s.startswith("#if"):
                parent_keep = all(x[2] for x in stack)
                stack.append([False, False, parent_keep])
            elif s.startswith("#else") and stack:
                if stack[-1][0]:
                    parent_keep = all(x[2] for x in stack[:-1])
                    stack[-1][1] = True
                    stack[-1][2] = (not stack[-1][2]) and parent_keep
                    out.append("\n")
                    continue
            elif s.startswith("#endif") and stack:
                was_casm = stack[-1][0]
                stack.pop()
                if was_casm:
                    out.append("\n")
                    continue
        if all(x[2] for x in stack):
            out.append(line)
        else:
            out.append("\n")
    return "".join(out)


def is_ptr_kind(k):
    return k in ("P", "PN", "PF")


def is_w16_kind(k):
    return k in ("I16", "U16", "I8", "U8")


def is_w32_kind(k):
    return k in ("I32", "U32")


def c_type_for(k):
    return {
        "V": "void",
        "P": "void *",
        "PN": "void *",
        "PF": "void *",
        "I8": "int8_t",
        "U8": "uint8_t",
        "I16": "int16_t",
        "U16": "uint16_t",
        "I32": "int32_t",
        "U32": "uint32_t",
    }[k]


def sig_abi_equal(s_sig, t_sig, s_regs, t_regs):
    # On arm64 ABI, caller zero-extends U16/U8 and sign-extends I16/I8; exact signedness+width must match!
    if s_sig[0] != t_sig[0] or len(s_sig[1]) != len(t_sig[1]):
        return False
    for a, b in zip(s_sig[1], t_sig[1]):
        if is_ptr_kind(a) and is_ptr_kind(b):
            continue
        if a != b:
            return False
    if s_regs and t_regs and s_regs != t_regs:
        return False
    return True


def try_build_adapter(stub_name, s_ret, s_params, tgt_name, t_ret, t_params, tgt_file, s_regs=None, t_regs=None):
    """Attempt to synthesize a type-safe C adapter from (s_ret, s_params) -> (t_ret, t_params).
    Handles exact arm64 U16/I16/U8/I8 extension, Borland reg-args permutations, FAR vs NEAR pointers,
    and I32/U32 <-> PF far-pointer handles."""
    t_decl_args = ", ".join(c_type_for(k) for k in t_params) or "void"
    s_decl_args = ", ".join(f"{c_type_for(k)} a{i}" for i, k in enumerate(s_params)) or "void"
    ret_c = c_type_for(s_ret)
    t_ret_c = c_type_for(t_ret)

    # Special-case 2-arg wait_for_mouse_release stubs (extra unused arg)
    if tgt_name == "wait_for_mouse_release" and len(s_params) == 2 and len(t_params) == 1:
        return (
            f"extern void wait_for_mouse_release(uint16_t);\n"
            f"{ret_c} {stub_name}({s_decl_args}) {{\n"
            f"    wait_for_mouse_release((uint16_t)a0);\n"
            + ("    return 0;\n" if s_ret != "V" else "")
            + "}\n"
        )

    # Case 1: Target takes 0 args (void) and is a seg001/seg003 reg-ABI function
    if len(t_params) == 0 and len(s_params) > 0:
        if tgt_file.startswith("seg001_"):
            default_regs = ["ax", "dx", "bx", "cx"]
            if len(s_params) <= 4:
                body = []
                for i, k in enumerate(s_params):
                    rname = s_regs[i] if (s_regs and i < len(s_regs)) else default_regs[i]
                    if is_ptr_kind(k):
                        body.append(f"    seg001_reg_{rname} = (int16_t)casm_native_ptr_to_ds16(a{i});")
                    else:
                        body.append(f"    seg001_reg_{rname} = (int16_t)(intptr_t)a{i};")
                call = f"{tgt_name}()"
                ret_stmt = f"    {call};" if s_ret == "V" else f"    return ({ret_c})(intptr_t){call};" if t_ret != "V" else f"    {call}; return 0;"
                return (
                    f"extern {t_ret_c} {tgt_name}(void);\n"
                    f"{ret_c} {stub_name}({s_decl_args}) {{\n"
                    + "\n".join(body) + "\n" + ret_stmt + "\n}\n"
                )
        if tgt_file.startswith("seg003_"):
            default_regs = ["ax", "dx", "bx", "cx"]
            if len(s_params) <= 4:
                body = []
                for i, k in enumerate(s_params):
                    rname = s_regs[i] if (s_regs and i < len(s_regs)) else default_regs[i]
                    if is_ptr_kind(k):
                        body.append(f"    seg003_reg_text = (uint8_t *)a{i};")
                        body.append(f"    seg003_reg_descriptor = (int16_t *)a{i};")
                        body.append(f"    seg003_reg_stream = (void *)a{i};")
                        body.append(f"    seg003_reg_{rname} = casm_native_ptr_to_ds16(a{i});")
                    else:
                        body.append(f"    seg003_reg_{rname} = (uint16_t)(uintptr_t)a{i};")
                call = f"{tgt_name}()"
                ret_stmt = f"    {call};" if s_ret == "V" else f"    return ({ret_c})(intptr_t){call};" if t_ret != "V" else f"    {call}; return 0;"
                return (
                    f"extern {t_ret_c} {tgt_name}(void);\n"
                    f"{ret_c} {stub_name}({s_decl_args}) {{\n"
                    + "\n".join(body) + "\n" + ret_stmt + "\n}\n"
                )
        # Otherwise extra ignored reg/dummy arg (e.g. poll_mouse_input_state())
        call = f"{tgt_name}()"
        ret_stmt = f"    {call};" if s_ret == "V" else (f"    return ({ret_c})(intptr_t){call};" if t_ret != "V" else f"    {call}; return 0;")
        return f"extern {t_ret_c} {tgt_name}(void);\n{ret_c} {stub_name}({s_decl_args}) {{\n{ret_stmt}\n}}\n"

    # Permute caller arguments to match callee reg-args order (and stage mixed seg003 reg-ABI globals)
    preamble = []
    s_items = [(f"a{i}", k) for i, k in enumerate(s_params)]
    if tgt_name in ("read_pixel_at_coords", "write_pixel_at_coords") and s_regs and len(s_regs) <= len(s_params):
        t_reg_list = t_regs or []
        if set(t_reg_list).issubset(set(s_regs)) and len(s_regs) > len(t_reg_list):
            for i, r in enumerate(s_regs):
                if r not in t_reg_list:
                    sk = s_params[i]
                    if is_ptr_kind(sk):
                        preamble.append(f"    seg003_reg_{r} = casm_native_ptr_to_ds16(a{i});")
                    else:
                        preamble.append(f"    seg003_reg_{r} = (uint16_t)a{i};")
            perm = [s_regs.index(r) for r in t_reg_list] + list(range(len(s_regs), len(s_params)))
            s_items = [(f"a{i}", s_params[i]) for i in perm]
    elif s_regs and t_regs and s_regs != t_regs and len(s_regs) <= len(s_params):
        if set(t_regs).issubset(set(s_regs)):
            perm = [s_regs.index(r) for r in t_regs] + list(range(len(s_regs), len(s_params)))
            s_items = [(f"a{i}", s_params[i]) for i in perm]

    # Case 2: Dynamic-programming match of s_items -> t_params respecting PF/PN, U16/I16, U32/I32
    def match_slice(items, target_params):
        def match(si, ti):
            if si == len(items) and ti == len(target_params):
                return []
            if si >= len(items) or ti >= len(target_params):
                return None
            sa, sk = items[si]
            tk = target_params[ti]
            tc = c_type_for(tk)
            # Exact match or same-width signedness conversion
            if sk == tk or (is_ptr_kind(sk) and is_ptr_kind(tk)):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [sa] + rest
            # (PN host_ptr, w16 seg) -> PF/PN (redundant segment word for already-native near ptr)
            if sk == "PN" and si + 1 < len(items) and is_w16_kind(items[si + 1][1]) and is_ptr_kind(tk):
                rest = match(si + 2, ti + 1)
                if rest is not None:
                    return [sa] + rest
            if (is_w16_kind(sk) and is_w16_kind(tk)) or (is_w32_kind(sk) and is_w32_kind(tk)):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"({tc}){sa}"] + rest
            # (w16 off, w16 seg) -> PF
            if is_w16_kind(sk) and si + 1 < len(items) and is_w16_kind(items[si + 1][1]) and tk == "PF":
                rest = match(si + 2, ti + 1)
                if rest is not None:
                    return [f"dos_make_far_ptr((uint16_t){items[si+1][0]}, (uint16_t){sa})"] + rest
            # w16 near_off -> PN
            if is_w16_kind(sk) and tk == "PN":
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"dos_near_ptr((uint16_t){sa})"] + rest
            # (w16 off, w16 seg) -> PN fallback
            if is_w16_kind(sk) and si + 1 < len(items) and is_w16_kind(items[si + 1][1]) and is_ptr_kind(tk):
                rest = match(si + 2, ti + 1)
                if rest is not None:
                    return [f"dos_make_far_ptr((uint16_t){items[si+1][0]}, (uint16_t){sa})"] + rest
            # w32 -> (w16 lo, w16 hi)
            if is_w32_kind(sk) and is_w16_kind(tk) and ti + 1 < len(target_params) and is_w16_kind(target_params[ti + 1]):
                rest = match(si + 1, ti + 2)
                if rest is not None:
                    tc2 = c_type_for(target_params[ti + 1])
                    return [f"({tc})((uint32_t){sa} & 0xFFFFu)", f"({tc2})(((uint32_t){sa} >> 16) & 0xFFFFu)"] + rest
            # (w16 lo, w16 hi) -> w32
            if is_w16_kind(sk) and si + 1 < len(items) and is_w16_kind(items[si + 1][1]) and is_w32_kind(tk):
                rest = match(si + 2, ti + 1)
                if rest is not None:
                    return [f"({tc})((uint32_t)(uint16_t){sa} | ((uint32_t)(uint16_t){items[si+1][0]} << 16))"] + rest
            # w32 (packed seg:off) -> PF/PN
            if is_w32_kind(sk) and is_ptr_kind(tk):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"dos_far_ptr_from_u32((uint32_t){sa})"] + rest
            # PF/PN -> w32 (packed seg:off)
            if is_ptr_kind(sk) and is_w32_kind(tk):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"({tc})dos_ptr_to_far32({sa})"] + rest
            # PF -> (w16 off, w16 seg)
            if sk == "PF" and is_w16_kind(tk) and ti + 1 < len(target_params) and is_w16_kind(target_params[ti + 1]):
                rest = match(si + 1, ti + 2)
                if rest is not None:
                    tc2 = c_type_for(target_params[ti + 1])
                    return [f"({tc})dos_ptr_to_off({sa})", f"({tc2})dos_ptr_to_seg({sa})"] + rest
            # PN -> w16 near_off
            if sk == "PN" and is_w16_kind(tk):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"({tc})casm_native_ptr_to_ds16({sa})"] + rest
            # PN -> (w16 off, w16 seg) fallback
            if is_ptr_kind(sk) and is_w16_kind(tk) and ti + 1 < len(target_params) and is_w16_kind(target_params[ti + 1]):
                rest = match(si + 1, ti + 2)
                if rest is not None:
                    tc2 = c_type_for(target_params[ti + 1])
                    return [f"({tc})dos_ptr_to_off({sa})", f"({tc2})dos_ptr_to_seg({sa})"] + rest
            # w16 near_off -> PF fallback
            if is_w16_kind(sk) and is_ptr_kind(tk):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"dos_near_ptr((uint16_t){sa})"] + rest
            # PF -> w16 near_off fallback
            if is_ptr_kind(sk) and is_w16_kind(tk):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"({tc})casm_native_ptr_to_ds16({sa})"] + rest
            # w32 <-> w16
            if (is_w32_kind(sk) and is_w16_kind(tk)) or (is_w16_kind(sk) and is_w32_kind(tk)):
                rest = match(si + 1, ti + 1)
                if rest is not None:
                    return [f"({tc}){sa}"] + rest
            return None
        return match(0, 0)

    mapped_args = match_slice(s_items, t_params)
    # Targeted verified unused-arg adaptations (keeping general arity check strict)
    if mapped_args is None and tgt_name == "draw_centered_colored_text" and len(t_params) == 7:
        m6 = match_slice(s_items, t_params[:-1])
        if m6 is not None:
            mapped_args = m6 + ["0"]
    if mapped_args is None and tgt_name in ("adjust_tribe_relation", "purchase_ai_unit", "ov16_resolve_colony_raid"):
        if len(s_items) == len(t_params) + 1:
            mapped_args = match_slice(s_items[:-1], t_params)
    if mapped_args is None and tgt_name == "ovl02_routine_6c46" and len(s_items) == 0 and len(t_params) == 1:
        mapped_args = ["0"]
    if mapped_args is None:
        return None

    call = f"{tgt_name}({', '.join(mapped_args)})"
    if s_ret == "V":
        ret_stmt = f"    {call};"
    elif t_ret == "V":
        ret_stmt = f"    {call};\n    return 0;"
    elif is_ptr_kind(s_ret) and is_w16_kind(t_ret):
        ret_stmt = f"    return dos_near_ptr((uint16_t){call});"
    elif is_w16_kind(s_ret) and is_ptr_kind(t_ret):
        ret_stmt = f"    return ({ret_c})casm_native_ptr_to_ds16({call});"
    elif is_w32_kind(s_ret) and is_ptr_kind(t_ret):
        ret_stmt = f"    return ({ret_c})dos_ptr_to_far32({call});"
    elif is_ptr_kind(s_ret) and is_w32_kind(t_ret):
        ret_stmt = f"    return dos_far_ptr_from_u32((uint32_t){call});"
    else:
        ret_stmt = f"    return ({ret_c}){call};"

    body_lines = "\n".join(preamble + [ret_stmt])
    return (
        f"extern {t_ret_c} {tgt_name}({t_decl_args});\n"
        f"{ret_c} {stub_name}({s_decl_args}) {{\n"
        f"{body_lines}\n"
        f"}}\n"
    )


def emit_packed_viceroy_types():
    src = open(os.path.join(DECOMP_ROOT, "src/defs/viceroy_types.h")).read()
    # Pack all pure 16-bit DOS data structs (from OverlayMemoryCursor onward) while keeping CrtStream unpacked
    src = src.replace(
        "struct OverlayMemoryCursor {",
        "#pragma pack(push, 1)\nstruct OverlayMemoryCursor {",
    ).replace(
        "#endif",
        "#pragma pack(pop)\n"
        "extern void *dos_hal_read_far_slot(uint16_t ds_off);\n"
        "extern void *dos_hal_read_near_slot(uint16_t ds_off);\n"
        "extern uint8_t *casm_native_ds_ptr(uint16_t off);\n"
        "#endif",
    )
    out_p = os.path.join(OUT_DIR, "viceroy_types_packed.h")
    with open(out_p, "w") as f:
        f.write(src)
    return out_p


# Read-only DS-aliased pointer globals that must read live from g_dos_ds
# (because other modules write their 16-bit/32-bit offset/segment words in DGROUP).
LIVE_DS_FAR_SLOTS = {
    "ov25_terrain_storage": 0x015C,
    "ov25_feature_storage": 0x0160,
    "ov25_auxiliary_storage": 0x0164,
    "seg001_map_layer_a": 0x015C,
    "seg001_map_layer_b": 0x0160,
    "seg001_map_layer_c": 0x0164,
    "seg001_map_layer_d": 0x0168,
    "seg003_palette_anim_data": 0x036E,
    "ovl02_sprite_sheet_083e": 0x083E,
    "ovl05_sprite_table": 0x083E,
    "panel_sprite_bytes": 0x083E,
    "panel_sprite_metrics": 0x083E,
    "seg000_sprite_entries": (0x083E, 54),
    "sprite_resource": 0x083E,
    "debug_dialog_ptr": 0x0896,
    "menu_dialog": 0x0896,
    "europe_font_metrics_89e": 0x089E,
    "font_height_ptr": 0x089E,
    "ov25_normal_font": 0x089E,
    "ovl02_font_metrics_89e": 0x089E,
    "ovl05_font_89e": 0x089E,
    "panel_font": 0x089E,
    "pedia_font": 0x089E,
    "seg000_normal_font_data": 0x089E,
    "europe_font_metrics_268a": 0x268A,
    "ov25_dialog_font": 0x268A,
    "ovl05_font_268a": 0x268A,
    "seg000_text_buffer_base": 0x2D42,
}

LIVE_DS_NEAR_SLOTS = {
    "minimap_texture": 0x082C,
    "panel_pattern": 0x082C,
    "seg000_tile_overlay_b": 0x082C,
    "seg000_tile_overlay_a": 0x082E,
    "ovl10_pattern": 0x14BA,
    "seg000_dialog_pattern_surface": 0x14BA,
    "dialog_background_tile": 0x1F6C,
    "ovl01_selected_colony": 0x8542,
    "panel_current_colony_detail": 0x8542,
    "report_colony": 0x8542,
    "current_colony_row_ptr_u8": 0x8D4E,
    "current_native_nation": 0x8D4E,
    "ovl05_native_row": 0x8D4E,
    "ovl17_current_tribe_row": 0x8D4E,
}


def rewrite_live_ds_ptr_slots(txt):
    """Replace extern declarations of read-only DS-backed pointer globals with
    macros that read the live seg:off (far) or DS:off (near) value from g_dos_ds."""
    changed = False

    def _repl(m):
        nonlocal changed
        ty, sym = m.group(1).strip(), m.group(2)
        bias = 0
        if sym in LIVE_DS_FAR_SLOTS:
            spec = LIVE_DS_FAR_SLOTS[sym]
            off, bias = spec if isinstance(spec, tuple) else (spec, 0)
            reader = "dos_hal_read_far_slot"
        elif sym in LIVE_DS_NEAR_SLOTS:
            spec = LIVE_DS_NEAR_SLOTS[sym]
            off, bias = spec if isinstance(spec, tuple) else (spec, 0)
            reader = "dos_hal_read_near_slot"
        else:
            return m.group(0)
        clean_ty = re.sub(r'\b(?:__far|far|__near|near)\b', '', ty).strip()
        clean_ty = re.sub(r'\s+', ' ', clean_ty)
        changed = True
        if bias:
            return f"#define {sym} (({clean_ty})((uint8_t *){reader}(0x{off:04X}u) + {bias}u))"
        return f"#define {sym} (({clean_ty}){reader}(0x{off:04X}u))"

    new_txt = re.sub(
        r'^extern\s+([^;{}=()]+?\*)\s*([A-Za-z_][A-Za-z0-9_]*)\s*;',
        _repl,
        txt,
        flags=re.M,
    )
    return new_txt, changed


def rewrite_raw_ds_casts(txt):
    """Rewrite 16-bit DS-offset integer-to-pointer casts
    `(T *)(uintptr_t)(uint16_t)EXPR` into `(T *)casm_native_ds_ptr((uint16_t)(EXPR))`."""
    pat = re.compile(r'\(([^()]*?\*)\)\s*\(uintptr_t\)\s*\(uint16_t\)\s*')
    if not pat.search(txt):
        return txt, False
    out = []
    i = 0
    n = len(txt)
    changed = False
    while i < n:
        m = pat.search(txt, i)
        if not m:
            out.append(txt[i:])
            break
        j = m.end()
        if txt[j:].startswith("(far_uintptr_t)"):
            out.append(txt[i:j])
            i = j
            continue
        out.append(txt[i:m.start()])
        pty = m.group(1)
        if j < n and txt[j] == '(':
            depth = 1
            k = j + 1
            while k < n and depth > 0:
                if txt[k] == '(':
                    depth += 1
                elif txt[k] == ')':
                    depth -= 1
                k += 1
            expr = txt[j:k]
        else:
            km = re.match(r'[A-Za-z_0-9]+(?:(?:->|\.)[A-Za-z_0-9]+)*', txt[j:])
            k = j + (km.end() if km else 0)
            expr = txt[j:k]
        out.append(f"({pty})casm_native_ds_ptr((uint16_t)({expr}))")
        changed = True
        i = k
    return "".join(out), changed


def rewrite_far_uintptr_ops(txt):
    """Mechanically bridge 16-bit seg:off far_uintptr_t casts in UI overlays (ovl_02/04/10/23)
    to 64-bit native dos_ptr_to_{seg,off,far32} / dos_far_ptr_from_u32."""
    if "far_uintptr_t" not in txt:
        return txt, False
    # 1. Extract segment FIRST (may appear nested inside casm_make32):
    #    ((far_uintptr_t)IDENT >> 16) -> dos_ptr_to_seg(IDENT)
    txt = re.sub(
        r'\(\s*\(far_uintptr_t\)\s*([A-Za-z_][A-Za-z0-9_]*)\s*>>\s*16\s*\)',
        r'dos_ptr_to_seg(\1)',
        txt,
    )
    # 2. Extract offset: (uint16_t)(far_uintptr_t)IDENT -> dos_ptr_to_off(IDENT)
    txt = re.sub(
        r'\(uint16_t\)\s*\(far_uintptr_t\)\s*([A-Za-z_][A-Za-z0-9_]*)',
        r'dos_ptr_to_off(\1)',
        txt,
    )
    # 3. Pointer construction: (<ptr-type>)(far_uintptr_t)<expr>
    out = []
    i = 0
    n = len(txt)
    ptr_cast_re = re.compile(r'\(([^()]*?\*)\)\s*\(far_uintptr_t\)\s*')
    while i < n:
        m = ptr_cast_re.search(txt, i)
        if not m:
            out.append(txt[i:])
            break
        out.append(txt[i:m.start()])
        pty = m.group(1)
        j = m.end()
        if j < n and txt[j] == '(':
            depth = 1
            k = j + 1
            while k < n and depth > 0:
                if txt[k] == '(':
                    depth += 1
                elif txt[k] == ')':
                    depth -= 1
                k += 1
            expr = txt[j:k]
        else:
            km = re.match(r'[A-Za-z_0-9]+(?:(?:->|\.)[A-Za-z_0-9]+)*', txt[j:])
            k = j + (km.end() if km else 0)
            if k < n and txt[k] == '(':
                depth = 1
                k += 1
                while k < n and depth > 0:
                    if txt[k] == '(':
                        depth += 1
                    elif txt[k] == ')':
                        depth -= 1
                    k += 1
            expr = txt[j:k]
        expr_clean = expr.replace("(far_uintptr_t)", "(uint32_t)")
        out.append(f"({pty})dos_far_ptr_from_u32((uint32_t)({expr_clean}))")
        i = k
    txt = "".join(out)

    # 4. Full 32-bit seg:off conversion: (uint32_t)(far_uintptr_t)EXPR; or = (far_uintptr_t)EXPR;
    txt = re.sub(
        r'=\s*(?:\(uint32_t\)\s*)?\(far_uintptr_t\)\s*([^;]+);',
        r'= dos_ptr_to_far32(\1);',
        txt,
    )
    decls = (
        "extern uint16_t dos_ptr_to_seg(const void *p);\n"
        "extern uint16_t dos_ptr_to_off(const void *p);\n"
        "extern uint32_t dos_ptr_to_far32(const void *p);\n"
    )
    txt = decls + txt
    return txt, True


def find_ds_symbol_collisions(srcs):
    """Find extern data symbols declared at different @casm-mem DS addresses in different modules."""
    sym_addrs = {}
    for fn in srcs:
        base = os.path.basename(fn)[:-2]
        txt = open(fn, errors="replace").read()
        for m in re.finditer(
            r'/\*\s*@casm-mem\s+addr=0x([0-9a-fA-F]+)[^*]*\*/\s*extern\s+[^;]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])*\s*;',
            txt,
            re.S,
        ):
            addr = int(m.group(1), 16)
            sym = m.group(2)
            sym_addrs.setdefault(sym, {}).setdefault(addr, set()).add(base)
    # Map (module_base, sym) -> disambiguated_name for any symbol with >1 distinct DS address
    remap = {}
    extra_ds = {}
    for sym, amap in sym_addrs.items():
        if len(amap) > 1:
            for addr, mods in amap.items():
                mangled = f"{sym}__ds_{addr:04X}"
                extra_ds[mangled] = addr
                for mod in mods:
                    remap[(mod, sym)] = mangled
    return remap, extra_ds


def compile_37_modules(obj_dir):
    from concurrent.futures import ThreadPoolExecutor
    os.makedirs(obj_dir, exist_ok=True)
    packed_hdr = emit_packed_viceroy_types()
    srcs = sorted(
        glob.glob(os.path.join(DECOMP_ROOT, "src/resident/*.c"))
        + glob.glob(os.path.join(DECOMP_ROOT, "src/overlays/*.c"))
    )
    srcs = [s for s in srcs if "seg006_" not in s and "seg007_" not in s]
    ds_collision_remap, _ = find_ds_symbol_collisions(srcs)

    def build(s):
        base = os.path.basename(s)[:-2]
        obj = os.path.join(obj_dir, base + ".o")
        src_to_compile = s
        txt = open(s, errors="replace").read()
        modified = False
        # Disambiguate any @casm-mem symbol whose name collides with a different DS offset in another module.
        for (mod, sym), mangled in ds_collision_remap.items():
            if mod == base:
                txt = re.sub(rf'\b{re.escape(sym)}\b', mangled, txt)
                modified = True
        if base == "seg000_vga_sound_startup":
            # Honor the caller's gfx_struct surface descriptor (e.g. sample_sprite_color stack buffer).
            txt = (
                txt.replace(
                    "    struct Seg000SurfaceDesc surf = seg000_back_surface;\n"
                    "    (void)gfx_struct;\n"
                    "    seg000_copy_tile_16x16_impl(\n"
                    "        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,\n"
                    "        &surf, (int16_t)gfx_x, (int16_t)gfx_y);",
                    "    const struct Seg000SurfaceDesc *surf = (gfx_struct != 0)\n"
                    "        ? (const struct Seg000SurfaceDesc *)casm_native_ds_ptr((uint16_t)gfx_struct)\n"
                    "        : &seg000_back_surface;\n"
                    "    seg000_copy_tile_16x16_impl(\n"
                    "        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,\n"
                    "        surf, (int16_t)gfx_x, (int16_t)gfx_y);",
                )
                .replace(
                    "    struct Seg000SurfaceDesc surf = seg000_back_surface;\n"
                    "    (void)gfx_struct;\n"
                    "    seg000_copy_tile_16x16_masked_impl(\n"
                    "        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,\n"
                    "        &surf, (int16_t)gfx_x, (int16_t)gfx_y);",
                    "    const struct Seg000SurfaceDesc *surf = (gfx_struct != 0)\n"
                    "        ? (const struct Seg000SurfaceDesc *)casm_native_ds_ptr((uint16_t)gfx_struct)\n"
                    "        : &seg000_back_surface;\n"
                    "    seg000_copy_tile_16x16_masked_impl(\n"
                    "        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,\n"
                    "        surf, (int16_t)gfx_x, (int16_t)gfx_y);",
                )
            )
            modified = True
        if base == "seg003_ui_input_sprites":
            txt = (
                "extern void dos_hal_pump_vsync_timer(void);\n"
                "extern uint8_t g_dos_ram[];\n"
                + txt.replace(
                    "extern uint8_t seg003_vga_scratch_a[96];",
                    "#define seg003_vga_scratch_a (g_dos_ram + 0xAFF00u)",
                )
                .replace(
                    "extern uint8_t seg003_vga_scratch_b[96];",
                    "#define seg003_vga_scratch_b (g_dos_ram + 0xAFD50u)",
                )
                .replace(
                    "uint32_t get_vsync_timer_count(void) {\n",
                    "uint32_t get_vsync_timer_count(void) {\n    dos_hal_pump_vsync_timer();\n",
                )
                .replace(
                    "uint32_t get_game_timer_count(void) {\n",
                    "uint32_t get_game_timer_count(void) {\n    dos_hal_pump_vsync_timer();\n",
                )
            )
            modified = True
        if base == "ovl_26_save_load_setup":
            txt = (
                txt.replace(
                    "working_value = (uint16_t)(uintptr_t)&palette;",
                    "working_value = casm_native_ptr_to_ds16(&palette);",
                )
                .replace(
                    "dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)",
                    "dos_make_far_ptr(dos_get_ss(), casm_native_ptr_to_ds16(palette_ptr))",
                )
                .replace(
                    "save_stream_offset, 1, 0,",
                    "casm_native_ptr_to_ds16((void *)save_stream_offset), 1, 0,",
                )
                .replace(
                    "load_stream_offset, 1, 0,",
                    "casm_native_ptr_to_ds16((void *)load_stream_offset), 1, 0,",
                )
                .replace(
                    "write_save_signature(startup_save_signature_text, save_stream_offset)",
                    "write_save_signature(startup_save_signature_text, casm_native_ptr_to_ds16((void *)save_stream_offset))",
                )
            )
            modified = True
        if "dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)" in txt:
            txt = txt.replace(
                "dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)",
                "dos_make_far_ptr(dos_get_ss(), casm_native_ptr_to_ds16(",
            )
            # Close the added parenthesis before the matching ')' of dos_make_far_ptr
            out_s = []
            idx_s = 0
            needle = "dos_make_far_ptr(dos_get_ss(), casm_native_ptr_to_ds16("
            while True:
                pos = txt.find(needle, idx_s)
                if pos < 0:
                    out_s.append(txt[idx_s:])
                    break
                out_s.append(txt[idx_s:pos + len(needle)])
                k = pos + len(needle)
                depth = 2  # outer dos_make_far_ptr + inner casm_native_ptr_to_ds16
                while k < len(txt) and depth > 1:
                    if txt[k] == "(":
                        depth += 1
                    elif txt[k] == ")":
                        depth -= 1
                    k += 1
                # k now points just past the ')' that originally closed dos_make_far_ptr
                out_s.append(txt[pos + len(needle):k - 1] + "))")
                idx_s = k
            txt = "".join(out_s)
            modified = True
        if base == "ovl_01_main_loop":
            # Forward register-passed unit argument in AX to seg001 host wrappers.
            txt = (
                "extern int16_t seg001_reg_ax;\n"
                + txt.replace(
                    "    int16_t unit = active_unit;\n"
                    "    if (/* @casm form=or */ check_unit_is_attackable() == 0) goto advance_unit;",
                    "    int16_t unit = active_unit;\n"
                    "    seg001_reg_ax = unit;\n"
                    "    if (/* @casm form=or */ check_unit_is_attackable() == 0) goto advance_unit;",
                )
                .replace(
                    "    int16_t unit = active_unit;\n"
                    "    if (/* @casm form=or */ check_unit_is_attackable() != 0) goto process_selection;",
                    "    int16_t unit = active_unit;\n"
                    "    seg001_reg_ax = unit;\n"
                    "    if (/* @casm form=or */ check_unit_is_attackable() != 0) goto process_selection;",
                )
                .replace(
                    "  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) goto activate_single;",
                    "  seg001_reg_ax = top_unit;\n"
                    "  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) goto activate_single;",
                )
            )
            modified = True
        if base == "ovl_02_colony_screen":
            txt = (
                "extern int16_t seg001_reg_ax;\n"
                + txt.replace(
                    "  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {\n"
                    "    active_unit = unit;\n"
                    "  }",
                    "  seg001_reg_ax = unit;\n"
                    "  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {\n"
                    "    active_unit = unit;\n"
                    "  }",
                )
            )
            modified = True
        if base == "ovl_07_unit_movement":
            txt = (
                "extern int16_t seg001_reg_ax;\n"
                + txt.replace(
                    "        working_value = destination_chain;\n"
                    "        if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {",
                    "        working_value = destination_chain;\n"
                    "        seg001_reg_ax = destination_chain;\n"
                    "        if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {",
                )
            )
            modified = True
        if base == "ovl_12_native_ai_trade":
            txt = (
                "extern int16_t seg001_reg_ax, seg001_reg_dx;\n"
                + txt.replace(
                    "    /* @casm loc=ax */ int16_t loaded_value = idx;\n"
                    "    value = check_unit_is_vulnerable();",
                    "    /* @casm loc=ax */ int16_t loaded_value = idx;\n"
                    "    seg001_reg_ax = loaded_value;\n"
                    "    value = check_unit_is_vulnerable();",
                )
                .replace(
                    "    a = unit_index;\n"
                    "    radius = 6;\n"
                    "    explore_unit_visibility();",
                    "    a = unit_index;\n"
                    "    radius = 6;\n"
                    "    seg001_reg_ax = a;\n"
                    "    seg001_reg_dx = radius;\n"
                    "    explore_unit_visibility();",
                )
            )
            modified = True
        if base == "ovl_10_menu_bar":
            # In ovl10_find_group / ovl10_hit_test_menu / ovl10_mouse_select_group, `grp`
            # holds a 16-bit DS-relative offset loaded by dos_lds_es/dos_lds_ds; read fields
            # via dos_ds_load{8,16}. Also restore DS to dos_get_ss() (DOS_HAL_DS_SEG=0x237E),
            # never the hardcoded 1994 EXE DGROUP segment 0x1b5a!
            txt = (
                txt.replace(
                    "MENU_RESIDENT_DATA_SEGMENT = 0x1b5a",
                    "MENU_RESIDENT_DATA_SEGMENT = 0x237e",
                )
                .replace(
                    "first_off = (uint8_t *)(uintptr_t)(uint16_t)(far_uintptr_t)first;",
                    "first_off = first;",
                )
                .replace(
                    "if (/* @casm form=dir-rm */ grp->id == (uint16_t)work) {",
                    "if (dos_ds_load16((uint16_t)((uint16_t)(uintptr_t)grp + 10)) == (uint16_t)work) {",
                )
                .replace(
                    "  work = grp->left;\n  work += grp->label_width;",
                    "  work = (int16_t)dos_ds_load16((uint16_t)((uint16_t)(uintptr_t)grp + 2));\n"
                    "  work += (int16_t)dos_ds_load16((uint16_t)((uint16_t)(uintptr_t)grp + 4));",
                )
                .replace(
                    "if ((((uint8_t *)grp)[12] & MENU_GROUP_DISABLED) != 0) goto advance;",
                    "if ((dos_ds_load8((uint16_t)((uint16_t)(uintptr_t)grp + 12)) & MENU_GROUP_DISABLED) != 0) goto advance;",
                )
                .replace(
                    "*(uint8_t *)(uintptr_t)ptr &= MENU_ENABLE_MASK;",
                    "dos_ds_store8(ptr, (uint8_t)(dos_ds_load8(ptr) & MENU_ENABLE_MASK));",
                )
                .replace(
                    "*(uint8_t *)(uintptr_t)ptr &= MENU_ITEM_SHOW_MASK;",
                    "dos_ds_store8(ptr, (uint8_t)(dos_ds_load8(ptr) & MENU_ITEM_SHOW_MASK));",
                )
                .replace(
                    "if ((*(uint8_t *)(uintptr_t)ptr & MENU_ITEM_HIDDEN) == 0) {",
                    "if ((dos_ds_load8(ptr) & MENU_ITEM_HIDDEN) == 0) {",
                )
                .replace(
                    "ovl10_copy_split((uint16_t)(uintptr_t)separator, dos_get_ds(), (uint16_t)(uintptr_t)suffix, dos_get_ds())",
                    "ovl10_copy_split(dos_ptr_to_off(separator), dos_ptr_to_seg(separator), dos_ptr_to_off(suffix), dos_ptr_to_seg(suffix))",
                )
                .replace(
                    "    (/* @casm order=rtl stage=after-push */ crt_far_strcpy(\n"
                    "      (saved_grp->label =\n"
                    "        (/* @casm order=rtl form=sub-zero stage=after-push */ ovl10_pool_alloc_wide(\n"
                    "          (/* @casm form=inc */ (crt_far_strlen_and_helpers(label) + 1)),\n"
                    "          0,\n"
                    "          (uint8_t far *)(far_uintptr_t)(((uint32_t)p_seg << 16) | p_off)))),\n"
                    "      label));",
                    "    { uint8_t *_lbl = ovl10_pool_alloc_wide((uint16_t)(crt_far_strlen_and_helpers(label) + 1), 0, dos_far_ptr_from_u32(((uint32_t)p_seg << 16) | p_off));\n"
                    "      uint32_t _f = dos_ptr_to_far32(_lbl);\n"
                    "      ((uint16_t *)saved_grp)[7] = (uint16_t)_f; ((uint16_t *)saved_grp)[8] = (uint16_t)(_f >> 16);\n"
                    "      crt_far_strcpy(_lbl, label); }",
                )
                .replace(
                    "  (/* @casm order=rtl stage=after-push */ crt_far_strcpy(\n"
                    "    (((struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)prev << 16) | item))->label =\n"
                    "      (/* @casm order=rtl form=sub-zero stage=after-push */ ovl10_pool_alloc_wide((/* @casm form=inc */ (crt_far_strlen_and_helpers(label) + 1)), 0, (uint8_t far *)dialog + MENU_DIALOG_POOL_OFFSET))),\n"
                    "    label));",
                    "  { uint8_t *_lbl = ovl10_pool_alloc_wide((uint16_t)(crt_far_strlen_and_helpers(label) + 1), 0, (uint8_t *)dialog + MENU_DIALOG_POOL_OFFSET);\n"
                    "    uint32_t _f = dos_ptr_to_far32(_lbl);\n"
                    "    uint8_t *_it = dos_far_ptr_from_u32(((uint32_t)prev << 16) | item);\n"
                    "    ((uint16_t *)_it)[3] = (uint16_t)_f; ((uint16_t *)_it)[4] = (uint16_t)(_f >> 16);\n"
                    "    crt_far_strcpy(_lbl, label); }",
                )
            )
            modified = True
        if base == "ovl_23_dialog_engine":
            # Keep struct Ovl23Dialog exact 16-bit DOS 0x96-byte layout (4-byte seg:off fields,
            # not 8-byte host pointers) so OVL23_DIALOG_* byte offsets match struct fields.
            txt = (
                txt.replace(
                    "  struct Ovl23Portrait far *portrait;\n"
                    "  uint8_t far *portrait_key;\n",
                    "  uint32_t portrait;\n"
                    "  uint32_t portrait_key;\n",
                )
                .replace(
                    "  uint8_t far *surface;\n",
                    "  uint32_t surface;\n",
                )
                .replace(
                    "dialog->portrait_key = copy;",
                    "dialog->portrait_key = dos_ptr_to_far32(copy);",
                )
                .replace(
                    "dialog_effective_font(dialog->surface)",
                    "dialog_effective_font(dos_far_ptr_from_u32(dialog->surface))",
                )
                .replace(
                    "dialog_ptr->surface = (uint8_t far *)(far_uintptr_t)dialog_surface_handle;",
                    "dialog_ptr->surface = dialog_surface_handle;",
                )
            )
            modified = True
        if base == "ovl_21_map_renderer":
            # Fix sample_sprite_color and sample_tile_color: pack their 4 stack locals
            # into a real contiguous 8-byte DOS surface descriptor {h, s, off, seg}.
            txt = (
                txt.replace(
                    "uint8_t sample_sprite_color(int16_t sprite) {\n"
                    "  uint16_t surface_segment;\n"
                    "  uint8_t *surface_offset;\n"
                    "  int16_t surface_height, surface_stride;\n"
                    "  uint8_t pixels[256];\n"
                    "  int16_t dimension = 16;\n"
                    "  surface_height = dimension;\n"
                    "  surface_stride = dimension;\n"
                    "  surface_offset = &pixels[0];\n"
                    "  surface_segment = dos_get_ss();\n"
                    "  {\n"
                    "    int16_t selected_sprite = sprite;\n"
                    "    int16_t *descriptor = &surface_height;\n"
                    "    ovl21_draw_sprite_sample(selected_sprite, descriptor, 0, 0, sprite_sheet_offset, sprite_sheet_segment);\n"
                    "  }\n"
                    "  return pixels[136];\n"
                    "}",
                    "uint8_t sample_sprite_color(int16_t sprite) {\n"
                    "  uint8_t pixels[256] = {0};\n"
                    "  struct { int16_t h; int16_t s; uint16_t off; uint16_t seg; } desc;\n"
                    "  desc.h = 16; desc.s = 16;\n"
                    "  desc.off = casm_native_ptr_to_ds16(&pixels[0]);\n"
                    "  desc.seg = dos_get_ss();\n"
                    "  ovl21_draw_sprite_sample(sprite, (int16_t *)&desc, 0, 0, sprite_sheet_offset, sprite_sheet_segment);\n"
                    "  return pixels[136];\n"
                    "}",
                )
                .replace(
                    "uint8_t sample_tile_color(int16_t tile) {\n"
                    "  uint16_t surface_segment, surface_offset;\n"
                    "  int16_t surface_height, surface_stride;\n"
                    "  uint8_t pixels[256];\n"
                    "  int16_t dimension = 16;\n"
                    "  surface_height = dimension;\n"
                    "  surface_stride = dimension;\n"
                    "  surface_offset = (uint16_t)(uintptr_t)&pixels[0];\n"
                    "  surface_segment = dos_get_ss();\n"
                    "  (/* @casm order=rtl */ copy_tile_sample(tile_sheet_offset, tile_sheet_segment, tile, (uint16_t)(uintptr_t)&surface_height, 0, 0));\n"
                    "  return pixels[136];\n"
                    "}",
                    "uint8_t sample_tile_color(int16_t tile) {\n"
                    "  uint8_t pixels[256] = {0};\n"
                    "  struct { int16_t h; int16_t s; uint16_t off; uint16_t seg; } desc;\n"
                    "  desc.h = 16; desc.s = 16;\n"
                    "  desc.off = casm_native_ptr_to_ds16(&pixels[0]);\n"
                    "  desc.seg = dos_get_ss();\n"
                    "  copy_tile_sample(tile_sheet_offset, tile_sheet_segment, tile, casm_native_ptr_to_ds16(&desc), 0, 0);\n"
                    "  return pixels[136];\n"
                    "}",
                )
                .replace(
                    "struct NationMapView *view = (struct NationMapView *)(uintptr_t)(slot + (uint16_t)(uintptr_t)&nation_view_records[0]);",
                    "struct NationMapView *view = (struct NationMapView *)((uint8_t *)&nation_view_records[0] + slot);",
                )
                .replace(
                    "view = (struct NationMapView *)(uintptr_t)(slot + (uint16_t)(uintptr_t)&nation_view_records[0]);",
                    "view = (struct NationMapView *)((uint8_t *)&nation_view_records[0] + slot);",
                )
            )
            # Bind the 3 split-word far cursors in a generated build copy
            # without modifying src/overlays/ovl_21_map_renderer.c.
            txt = txt.replace(
                "extern uint8_t *terrain_cursor;",
                "#define terrain_cursor (dos_make_far_ptr(terrain_cursor_segment, terrain_cursor_offset))",
            ).replace(
                "extern uint8_t *feature_cursor;",
                "#define feature_cursor (dos_make_far_ptr(feature_cursor_segment, feature_cursor_offset))",
            ).replace(
                "extern uint8_t *visibility_cursor;",
                "#define visibility_cursor (dos_make_far_ptr(visibility_cursor_segment, visibility_cursor_offset))",
            )
            modified = True
        if base == "ovl_05_advisors_score":
            # Avoid 16-bit pointer truncation of DS/stack pointers in advisor reports & HOF.
            txt = (
                txt.replace(
                    "    int16_t player_offset = nation_index * PLAYER_STRIDE;\n"
                    "    player_offset += (int16_t)(uintptr_t)player_array;\n"
                    "    crt_strcat(text_buffer, (uint8_t *)(uintptr_t)player_offset);",
                    "    crt_strcat(text_buffer, (uint8_t *)player_array + (nation_index * PLAYER_STRIDE));",
                )
                .replace(
                    "tribe_bx = (int16_t)(uintptr_t)ovl05_native_row;",
                    "tribe_bx = (int16_t)casm_native_ptr_to_ds16(ovl05_native_row);",
                )
                .replace(
                    "active_palette_offset = (int16_t)(uintptr_t)palette_buffer;",
                    "active_palette_offset = (int16_t)casm_native_ptr_to_ds16(palette_buffer);",
                )
                .replace(
                    "    /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);\n"
                    "    /* @casm loc=si */ uint16_t src_off = (uint16_t)(uintptr_t)(line_buffer_tail + off);\n"
                    "    uint16_t stack_seg = dos_get_ss();\n"
                    "    dos_set_es(stack_seg);\n"
                    "    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);",
                    "    crt_memcpy(records + off, records + off - 0x2a, 42);",
                )
                .replace(
                    "      uint16_t src_ptr = (uint16_t)(uintptr_t)new_record;\n"
                    "      /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);\n"
                    "      /* @casm loc=si */ uint16_t src_off = src_ptr;\n"
                    "      dos_set_es(dos_get_ss());\n"
                    "      /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);",
                    "      crt_memcpy(records + off, new_record, 42);",
                )
                .replace(
                    "record_offset = *(uint8_t *)(uintptr_t)record_offset;",
                    "record_offset = *casm_ds_u8_ptr((uint16_t)record_offset);",
                )
                .replace(
                    "type_ptr = (uint8_t *)(uintptr_t)type_addr;",
                    "type_ptr = casm_ds_u8_ptr((uint16_t)type_addr);",
                )
                .replace(
                    "crt_strcpy(text_buffer, (uint8_t *)(uintptr_t)name_offset)",
                    "crt_strcpy(text_buffer, casm_ds_u8_ptr((uint16_t)name_offset))",
                )
            )
            modified = True
        if base == "seg002_colony_economy":
            # Wire real seg000 treasury formatters instead of portable (void)0 stubs.
            txt = (
                "extern uint16_t dos_ptr_to_off(const void *);\n"
                "extern uint16_t dos_ptr_to_seg(const void *);\n"
                "extern void format_and_render_text(uint16_t, uint16_t, uint16_t, uint16_t);\n"
                "extern void format_and_print_str(uint16_t, uint16_t);\n"
                + txt.replace(
                    "#define append_treasury_value(a, b) (void)0",
                    "#define append_treasury_value(a, b) format_and_render_text(dos_ptr_to_off((a)), dos_ptr_to_seg((a)), (uint16_t)(b), (uint16_t)((uint32_t)(b) >> 16))",
                ).replace(
                    "#define print_treasury_value(a) (void)0",
                    "#define print_treasury_value(a) format_and_print_str((uint16_t)(a), (uint16_t)((uint32_t)(a) >> 16))",
                )
            )
            modified = True
        if base == "ovl_04_europe_market":
            # Avoid 16-bit truncation of stack addresses passed as DS-relative out-ptrs,
            # and bind the 3 sprite-sheet static-NULL stubs to live DS:0x083E.
            txt = (
                txt.replace(
                    "static struct euQ_SpriteSheet far * euQ_sprite_sheet = 0;",
                    "#define euQ_sprite_sheet ((struct euQ_SpriteSheet *)dos_hal_read_far_slot(0x083Eu))",
                )
                .replace(
                    "static uint8_t far * euQ_sheet = 0;",
                    "#define euQ_sheet ((uint8_t *)dos_hal_read_far_slot(0x083Eu))",
                )
                .replace(
                    "static struct euR_SpriteSheet far * euR_sheet = 0;",
                    "#define euR_sheet ((struct euR_SpriteSheet *)dos_hal_read_far_slot(0x083Eu))",
                )
                .replace(
                    "(int16_t)(uintptr_t)&slot_counter",
                    "(int16_t)casm_native_ptr_to_ds16(&slot_counter)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&row_layout",
                    "(int16_t)casm_native_ptr_to_ds16(&row_layout)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&hit_x",
                    "(int16_t)casm_native_ptr_to_ds16(&hit_x)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&hit_y",
                    "(int16_t)casm_native_ptr_to_ds16(&hit_y)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&hit_width",
                    "(int16_t)casm_native_ptr_to_ds16(&hit_width)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&hit_height",
                    "(int16_t)casm_native_ptr_to_ds16(&hit_height)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&profession",
                    "(int16_t)casm_native_ptr_to_ds16(&profession)",
                )
                .replace(
                    "#define euS_render_unit_tile render_unit_tile",
                    "#define euS_render_unit_tile(unit, flags, x, scale, width, y) render_unit_tile((x), (flags), (unit), (scale), (width), (y))",
                )
            )
            modified = True
        if base == "ovl_02_colony_screen":
            # Avoid 16-bit truncation of stack/DS pointers and bridge 16-bit DS-offset casts.
            txt = (
                txt.replace(
                    "(int16_t)(uintptr_t)&ovl02_word_2da8",
                    "(int16_t)casm_native_ptr_to_ds16(&ovl02_word_2da8)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&field_x",
                    "(int16_t)casm_native_ptr_to_ds16(&field_x)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&field_y",
                    "(int16_t)casm_native_ptr_to_ds16(&field_y)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&tile_x",
                    "(int16_t)casm_native_ptr_to_ds16(&tile_x)",
                )
                .replace(
                    "(int16_t)(uintptr_t)&tile_y",
                    "(int16_t)casm_native_ptr_to_ds16(&tile_y)",
                )
                .replace(
                    "(int16_t)(uintptr_t)((uint8_t *)cargo_yields + saved_offset)",
                    "(int16_t)casm_native_ptr_to_ds16((uint8_t *)cargo_yields + saved_offset)",
                )
                .replace(
                    "(uint8_t *)(uintptr_t)(text_ptr = (int16_t)(uintptr_t)ovl02_uo_read_option_line())",
                    "ovl02_uo_read_option_line()",
                )
                .replace(
                    "*(uint16_t *)(uintptr_t)(record_offset + 0x5230)",
                    "*(uint16_t *)casm_ds_u8_ptr((uint16_t)(record_offset + 0x5230))",
                )
                .replace(
                    "*(uint8_t *)(uintptr_t)(type_off + 0x5232)",
                    "*casm_ds_u8_ptr((uint16_t)(type_off + 0x5232))",
                )
                .replace(
                    "++*((uint8_t *)(uintptr_t)record_offset + 5);",
                    "++*(casm_ds_u8_ptr((uint16_t)record_offset) + 5);",
                )
                .replace(
                    "(uint8_t far *)(far_uintptr_t)dos_make_far_ptr(dos_get_ss(), (uintptr_t)(buffer = text))",
                    "(buffer = text)",
                )
                .replace(
                    "(uint8_t far *)(far_uintptr_t)dos_make_far_ptr(dos_get_ss(), (uintptr_t)text)",
                    "text",
                )
                .replace(
                    "(uint8_t far *)dos_far_ptr_from_u32((uint32_t)(dos_make_far_ptr(dos_get_ss(), (uintptr_t)(buffer = text))))",
                    "(buffer = text)",
                )
                .replace(
                    "((struct Colony *)((uintptr_t)record + saved))",
                    "((struct Colony *)casm_ds_u8_ptr((uint16_t)(record + saved)))",
                )
                .replace(
                    "((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x40))",
                    "casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x40))",
                )
                .replace(
                    "((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x20))",
                    "casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x20))",
                )
                .replace(
                    "((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x70))",
                    "casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x70))",
                )
                .replace(
                    "((uint8_t *)(uintptr_t)((uint16_t)record_offset + (uint16_t)0x8d62))",
                    "casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + (uint16_t)0x8d62))",
                )
                .replace(
                    "((uint8_t *)(uintptr_t)(record_offset + 0x84))",
                    "casm_ds_u8_ptr((uint16_t)(record_offset + 0x84))",
                )
                .replace(
                    "(uint8_t *)(uintptr_t)(/* @casm form=inc */ (ovl02_selected_colony_offset + 2))",
                    "casm_ds_u8_ptr((uint16_t)(ovl02_selected_colony_offset + 2))",
                )
                .replace(
                    "uint16_t name_off = (uint16_t)(uintptr_t)colony + 2;",
                    "uint16_t name_off = casm_native_ptr_to_ds16(colony + 2);",
                )
            )
            # Rewrite all remaining (T *)(uintptr_t)<ds_offset_var> casts in ovl_02.
            txt = re.sub(
                r"\((struct Colony|uint8_t|int8_t|int16_t)\s*\*\)\(uintptr_t\)"
                r"(ovl02_selected_colony_offset|record_offset|saved_offset|record|saved_ptr|current_ptr|colony_dst|colony_name|sprite)\b",
                r"((\1 *)casm_ds_u8_ptr((uint16_t)\2))",
                txt,
            )
            modified = True
        if base == "seg003_ui_input_sprites":
            # 1. Fix hardcoded 0x1B5A DGROUP segment in init_mouse_driver/timer init to live dos_get_ds().
            # 2. Dispatch mouse motion through seg003_mouse_event_dispatch() in get_cursor_position()
            #    so Colonization's authentic VGA arrow & dragged-sprite cursor tracks live SDL motion
            #    (on real DOS, an async INT 33h IRQ callback updated scaled_cursor_x/y; natively we poll).
            # 3. Fix render_sprite_with_shadow(): back local_surface with DS:0xF300 (256-byte scratch
            #    buffer in free upper DGROUP) and call bounds-checked HAL sprite blit helpers so
            #    dragging units/cargo in Colony Screen & Europe never dereferences NULL!
            txt = (
                "extern void seg000_draw_sprite_clipped_ext(const uint16_t *surf, int16_t sprite, int16_t x, int16_t y, uint16_t off, uint16_t seg);\n"
                "extern void seg000_blit_sprite_solid_color_ext(const uint16_t *surf, int16_t sprite, int16_t x, uint8_t color, int16_t y, uint16_t off, uint16_t seg);\n"
                + txt.replace(
                    "seg003_cursor_surface.data_segment = 0x1B5A;",
                    "seg003_cursor_surface.data_segment = dos_get_ds();",
                )
                .replace(
                    "seg003_active_timer_segment = 0x1B5A;",
                    "seg003_active_timer_segment = dos_get_ds();",
                )
                .replace(
                    "    if (seg003_mouse_present_word != 0) {\n"
                    "        seg003_mouse_query_driver(&buttons, &cur_x, &cur_y);\n"
                    "        scale_cursor_position(&cur_x, &cur_y);\n"
                    "    }",
                    "    if (seg003_mouse_present_word != 0) {\n"
                    "        seg003_mouse_query_driver(&buttons, &cur_x, &cur_y);\n"
                    "        scale_cursor_position(&cur_x, &cur_y);\n"
                    "        if (seg003_custom_cursor_mode != 0 && (cur_x != scaled_cursor_x || cur_y != scaled_cursor_y)) {\n"
                    "            seg003_mouse_event_dispatch((uint16_t)(cur_x << seg003_mouse_coord_x_shift), cur_y, 0);\n"
                    "        }\n"
                    "        saved_x = cur_x;\n"
                    "        saved_y = cur_y;\n"
                    "    }",
                )
                .replace(
                    "    uint8_t buffer[17 * 17];\n"
                    "    struct Seg003SurfaceDesc local_surface;\n"
                    "    int16_t last_row = 0;\n"
                    "    int16_t last_col = 0;\n"
                    "    int16_t idx;\n"
                    "\n"
                    "    casm_memset_bytes(buffer, 0xFFu, (uint16_t)sizeof(buffer));\n"
                    "\n"
                    "    local_surface.height = 17;\n"
                    "    local_surface.stride = 17;\n"
                    "    local_surface.data_offset = 0;\n"
                    "    local_surface.data_segment = 0;\n"
                    "\n"
                    "    /* Render into the local 17x17 buffer. */\n"
                    "    seg003_draw_sprite_clipped_impl(\n"
                    "        (int16_t)sprite_index,\n"
                    "        0,\n"
                    "        &local_surface,\n"
                    "        0,\n"
                    "        (uint16_t)cursor_off,\n"
                    "        (uint16_t)cursor_seg\n"
                    "    );",
                    "    uint8_t *buffer = g_dos_ds + 0xF400u;\n"
                    "    struct Seg003SurfaceDesc local_surface;\n"
                    "    int16_t last_row = 0;\n"
                    "    int16_t last_col = 0;\n"
                    "    int16_t idx;\n"
                    "\n"
                    "    casm_memset_bytes(buffer, 0xFFu, 289u);\n"
                    "\n"
                    "    local_surface.height = 17;\n"
                    "    local_surface.stride = 17;\n"
                    "    local_surface.data_offset = 0xF400u;\n"
                    "    local_surface.data_segment = dos_get_ds();\n"
                    "\n"
                    "    /* All callers pass (sprite_index, off_083a, seg_083c); swap param names to match. */\n"
                    "    seg000_draw_sprite_clipped_ext(\n"
                    "        (const uint16_t *)&local_surface,\n"
                    "        (int16_t)sprite_index,\n"
                    "        0,\n"
                    "        0,\n"
                    "        (uint16_t)cursor_seg,\n"
                    "        (uint16_t)cursor_off\n"
                    "    );",
                )
                .replace(
                    "    uint8_t pixel_buffer[256];\n"
                    "    struct Seg003SurfaceDesc local_surface;\n"
                    "    int16_t shadow_displacement = 0;\n"
                    "    const uint8_t *header_bytes;\n"
                    "    int16_t center_x;\n"
                    "    int16_t center_y;\n"
                    "\n"
                    "    casm_memset_bytes(pixel_buffer, 0xFFu, 256u);\n"
                    "\n"
                    "    local_surface.height = 16;\n"
                    "    local_surface.stride = 16;\n"
                    "    local_surface.data_offset = 0;\n"
                    "    local_surface.data_segment = 0;\n"
                    "\n"
                    "    if (shadow_flag != 0) {\n"
                    "        blit_sprite_solid_color(sprite_index, 0, 0, 0, 0, sprite_off, sprite_seg);\n"
                    "        shadow_displacement = 2;\n"
                    "    }\n"
                    "\n"
                    "    seg003_draw_sprite_clipped_impl(\n"
                    "        (int16_t)sprite_index,\n"
                    "        0,\n"
                    "        &local_surface,\n"
                    "        shadow_displacement,\n"
                    "        (uint16_t)sprite_off,\n"
                    "        (uint16_t)sprite_seg\n"
                    "    );\n"
                    "\n"
                    "    header_bytes = dos_make_far_ptr(\n"
                    "        (uint16_t)sprite_seg,\n"
                    "        (uint16_t)((uint16_t)sprite_off + (uint16_t)sprite_index * 12u + 54u)\n"
                    "    );\n"
                    "    center_x = (int16_t)(((uint16_t)header_bytes[8] | ((uint16_t)header_bytes[9] << 8)) >> 1);\n"
                    "    center_y = (int16_t)(((uint16_t)header_bytes[10] | ((uint16_t)header_bytes[11] << 8)) >> 1);",
                    "    uint8_t *pixel_buffer = g_dos_ds + 0xF300u;\n"
                    "    struct Seg003SurfaceDesc local_surface;\n"
                    "    int16_t shadow_displacement = 0;\n"
                    "    const uint8_t *header_bytes;\n"
                    "    int16_t center_x = 8;\n"
                    "    int16_t center_y = 8;\n"
                    "\n"
                    "    casm_memset_bytes(pixel_buffer, 0xFFu, 256u);\n"
                    "\n"
                    "    local_surface.height = 16;\n"
                    "    local_surface.stride = 16;\n"
                    "    local_surface.data_offset = 0xF300u;\n"
                    "    local_surface.data_segment = dos_get_ds();\n"
                    "\n"
                    "    if (shadow_flag != 0) {\n"
                    "        seg000_blit_sprite_solid_color_ext((const uint16_t *)&local_surface, sprite_index, 0, 0, 0, (uint16_t)sprite_off, (uint16_t)sprite_seg);\n"
                    "        shadow_displacement = 2;\n"
                    "    }\n"
                    "\n"
                    "    seg000_draw_sprite_clipped_ext(\n"
                    "        (const uint16_t *)&local_surface,\n"
                    "        (int16_t)sprite_index,\n"
                    "        0,\n"
                    "        shadow_displacement,\n"
                    "        (uint16_t)sprite_off,\n"
                    "        (uint16_t)sprite_seg\n"
                    "    );\n"
                    "\n"
                    "    header_bytes = dos_make_far_ptr(\n"
                    "        (uint16_t)sprite_seg,\n"
                    "        (uint16_t)((uint16_t)sprite_off + (uint16_t)(sprite_index & 0x7FFF) * 12u + 54u)\n"
                    "    );\n"
                    "    if (header_bytes) {\n"
                    "        center_x = (int16_t)(((uint16_t)header_bytes[8] | ((uint16_t)header_bytes[9] << 8)) >> 1);\n"
                    "        center_y = (int16_t)(((uint16_t)header_bytes[10] | ((uint16_t)header_bytes[11] << 8)) >> 1);\n"
                    "    }",
                )
            )
            modified = True
        if base == "seg000_vga_sound_startup":
            # Resolve host-stack near offsets (>= 0xF800) via casm_native_ds_ptr in call_chain_0062_11B4.
            txt = txt.replace(
                "seg000_append_nth_string(dos_make_far_ptr(dos_get_ds(), dst_off), (uint16_t)index);",
                "seg000_append_nth_string(casm_native_ds_ptr((uint16_t)dst_off), (uint16_t)index);",
            )
            modified = True
        if base == "seg001_map_units_combat":
            # 1. Keep host pointer slot g_dos_ptr_slot_8D4E (current_native_nation) in sync with DS:0x8D4E.
            # 2. Fix append_unit_type_format macro (was passing fmt_id as dst_off and 0="Spring" as index!).
            # 3. Fix NationDisplayLookup stride-6 lookup at DS:0x8CFA/0x8CFC (native tribe names!).
            # 4. On Independence Victory (turn_independence_pending != 0), run show_endgame_report() +
            #    @SCORED dialog in-process instead of DOS-chaining to 16-bit CLOSING.EXE ("Chain failed.").
            txt = (
                "extern void dos_hal_sync_ptr_slots_from_ds(void);\n"
                "extern void show_endgame_report(void);\n"
                + txt.replace(
                    "/* @casm form=moffs */ current_colony_row_ptr = row;",
                    "current_colony_row_ptr = row; dos_hal_sync_ptr_slots_from_ds();",
                )
                .replace(
                    "  turn_overlay_process_nation_colonies();",
                    "  if (nation_idx >= 0 && nation_idx < 4) { CASM_DS_U16(0x84FC) = (uint16_t)(0x8808u + (uint16_t)nation_idx * 316u); dos_hal_sync_ptr_slots_from_ds(); }\n  turn_overlay_process_nation_colonies();",
                )
                .replace(
                    "#define append_unit_type_format(buf, fmt_id) call_chain_0062_11B4((uint16_t)(fmt_id), (int16_t)0)",
                    "#define append_unit_type_format(buf, fmt_id) call_chain_0062_11B4((int16_t)casm_native_ptr_to_ds16(buf), (int16_t)(fmt_id))",
                )
                .replace(
                    "return (/* @casm form=shift-add */ NationDisplayLookup[idx]).value_a;",
                    "return *(int16_t *)(g_dos_ds + 0x8CFAu + (uint16_t)idx * 6u);",
                )
                .replace(
                    "return (/* @casm form=shift-add */ NationDisplayLookup[idx]).value_b;",
                    "return *(int16_t *)(g_dos_ds + 0x8CFCu + (uint16_t)idx * 6u);",
                )
                .replace(
                    "return (/* @casm form=shift-add */ NationDisplayLookup[index]).value_a;",
                    "return *(int16_t *)(g_dos_ds + 0x8CFAu + (uint16_t)index * 6u);",
                )
                .replace(
                    "return (/* @casm form=shift-add */ NationDisplayLookup[index]).value_b;",
                    "return *(int16_t *)(g_dos_ds + 0x8CFCu + (uint16_t)index * 6u);",
                )
                .replace(
                    "  turn_overlay_show_turn_message_10(10);\n"
                    "  turn_game_active_word = 0;\n"
                    "  build_turn_message_b();",
                    "  turn_independence_pending = 0;\n"
                    "  *(int16_t *)(g_dos_ds + 0x53A2u) = 1;\n"
                    "  show_endgame_report();\n"
                    "  init_display_and_redraw();\n"
                    "  if (turn_overlay_dialog(g_dos_ds + 0x0F93u) == 2) {\n"
                    "    turn_game_active_word = 1;\n"
                    "  } else {\n"
                    "    turn_game_active_word = 0;\n"
                    "  }\n"
                    "  turn_game_options_low |= 0x10;",
                )
            )
            modified = True
        if base == "ovl_01_main_loop":
            # Fix ovl01_routine_1078 return value: callers (ovl01_routine_10f0) check
            # `done |= ovl01_routine_1078_veneer()`, so returning void dropped all overworld
            # drag-to-move, unit-select, and sidebar click completions!
            txt = (
                txt.replace(
                    "void ovl01_routine_1078(void) {\n",
                    "int16_t ovl01_routine_1078(void) {\n",
                )
                .replace(
                    "  click_result = cursor_mode;\n"
                    "  int16_t handler_value = click_result;\n"
                    "  return;\n"
                    "handle_scroll:\n"
                    "  ovl01_routine_0fcc_veneer();\n"
                    "  int16_t scroll_result = click_result;\n"
                    "  /* @casm pad=nop */ return;\n",
                    "  click_result = cursor_mode;\n"
                    "  return click_result;\n"
                    "handle_scroll:\n"
                    "  ovl01_routine_0fcc_veneer();\n"
                    "  return click_result;\n",
                )
                .replace(
                    "finish:\n"
                    "#ifdef __CASM__\n"
                    "  int16_t result = click_result;\n"
                    "#else\n"
                    "  ;\n"
                    "#endif\n"
                    "  return;\n",
                    "finish:\n"
                    "  return click_result;\n",
                )
            )
            modified = True
        if base == "ovl_05_advisors_score":
            # Fix 64-bit Hall of Fame record copying, packed 42-byte endgame record struct,
            # and render_score_result palette/NULL-file/surface-descriptor handling.
            txt = (
                "extern uint8_t g_dos_ds[65536];\n"
                + txt.replace(
                    "  uint8_t line_buffer_tail[42];\n"
                    "  uint8_t line_buffer[38];",
                    "  uint8_t line_buffer_tail[42];\n"
                    "  uint8_t line_buffer[80];",
                )
                .replace(
                    "load_report_image(ovl05_woodpan2_name, screen_height, screen_width, report_surface_offset, report_surface_segment, 0, (uint8_t __far *)palette_buffer)",
                    "load_report_image(ovl05_woodpan2_name, screen_height, screen_width, report_surface_offset, report_surface_segment, 0, g_dos_ds + 0xF000u)",
                )
                .replace(
                    "report_upload_vga_palette((uint8_t __far *)palette_buffer);",
                    "report_upload_vga_palette(g_dos_ds + 0xF000u);",
                )
                .replace(
                    "crt_memcpy((copy_dst = saved_palette_head), palette_head, 12)",
                    "crt_memcpy((copy_dst = saved_palette_head), g_dos_ds + 0xF000u + 756u, 12)",
                )
                .replace(
                    "active_palette_offset = (int16_t)(uintptr_t)palette_buffer;",
                    "active_palette_offset = (int16_t)0xF000u;",
                )
                .replace(
                    "crt_memcpy(palette_head, saved_palette_head, 12);",
                    "crt_memcpy(g_dos_ds + 0xF000u + 756u, saved_palette_head, 12);",
                )
                .replace(
                    "ovl_24_thunk_1928__far_191F_0928(report_data_0000, ovl05_score_section);",
                    "ovl_24_thunk_1928__far_191F_0928(0, ovl05_score_section);",
                )
                .replace(
                    "      /* @casm loc=dx */ int16_t sprite_x;\n"
                    "      (/* @casm order=rtl */ report_draw_sprite_scaled((sprite_x = sprite->x_pos), 1, /* @casm form=lea */ &screen_height, 100, sprite->y_pos, sprite));",
                    "      uint16_t _rsurf[4] = { (uint16_t)screen_height, (uint16_t)screen_width, (uint16_t)report_surface_offset, (uint16_t)report_surface_segment };\n"
                    "      report_draw_sprite_scaled(sprite->x_pos, 1, (int16_t *)_rsurf, 100, sprite->y_pos, sprite);",
                )
                .replace(
                    "    /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);\n"
                    "    /* @casm loc=si */ uint16_t src_off = (uint16_t)(uintptr_t)(line_buffer_tail + off);\n"
                    "    uint16_t stack_seg = dos_get_ss();\n"
                    "    dos_set_es(stack_seg);\n"
                    "    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);",
                    "    crt_memcpy(records + off, records + off - 0x2a, 42);",
                )
                .replace(
                    "      uint16_t src_ptr = (uint16_t)(uintptr_t)new_record;\n"
                    "      /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);\n"
                    "      /* @casm loc=si */ uint16_t src_off = src_ptr;\n"
                    "      dos_set_es(dos_get_ss());\n"
                    "      /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);",
                    "      crt_memcpy(records + off, new_record, 42);",
                )
                .replace(
                    "void show_endgame_report(void) {\n"
                    "  /* The display veneer consumes the packed frame record beginning at\n"
                    "    text_buffer; the pinned locals preserve its original field layout. */\n"
                    "  int16_t result_copy;\n"
                    "  int16_t report_result;\n"
                    "  int16_t score;\n"
                    "  int16_t difficulty;\n"
                    "  int16_t state_word_b;\n"
                    "  int16_t state_word_a;\n"
                    "  int16_t option_flag;\n"
                    "  int16_t mode_flag;\n"
                    "  int16_t selected_nation;\n"
                    "  uint8_t text_buffer[24];\n"
                    "  int16_t rank_result;\n"
                    "  int16_t record_offset;\n"
                    "  uint8_t flags;\n"
                    "  uint16_t masked_flags;\n"
                    "  int16_t difficulty_value;\n"
                    "  record_offset = display_lookup_primary_index * PLAYER_STRIDE;\n"
                    "  record_offset += 21518;\n"
                    "  crt_strcpy(text_buffer, (uint8_t *)(uintptr_t)record_offset);\n"
                    "  selected_nation = display_lookup_primary_index;\n"
                    "  flags = ovl05_game_flags_lo;\n"
                    "  masked_flags = (uint16_t)flags & 1;\n"
                    "  mode_flag = masked_flags;\n"
                    "  flags = ovl05_game_flags_lo;\n"
                    "  masked_flags = (uint16_t)flags & 8;\n"
                    "  option_flag = masked_flags;\n"
                    "  state_word_a = year;\n"
                    "  state_word_b = autumn;\n"
                    "  difficulty_value = (uint8_t)score_difficulty_byte;\n"
                    "  difficulty = difficulty_value;\n"
                    "  score = (calculate_endgame_score(0));\n"
                    "  report_result = (get_endgame_report_result(1, &rank_result));\n"
                    "  result_copy = rank_result;\n"
                    "  display_endgame_report(text_buffer);\n"
                    "  return;\n"
                    "}",
                    "void show_endgame_report(void) {\n"
                    "  struct { uint8_t name[24]; int16_t selected_nation; int16_t mode_flag; int16_t option_flag; int16_t year_v; int16_t autumn_v; int16_t diff_v; int16_t score; int16_t report_result; int16_t result_copy; } rec;\n"
                    "  int16_t rank_result = 0;\n"
                    "  uint16_t record_offset = (uint16_t)(display_lookup_primary_index * PLAYER_STRIDE + 21518);\n"
                    "  crt_memset_and_labs((uint8_t *)&rec, 0, sizeof(rec));\n"
                    "  crt_strcpy(rec.name, g_dos_ds + record_offset);\n"
                    "  rec.selected_nation = display_lookup_primary_index;\n"
                    "  rec.mode_flag = (int16_t)(ovl05_game_flags_lo & 1);\n"
                    "  rec.option_flag = (int16_t)(ovl05_game_flags_lo & 8);\n"
                    "  rec.year_v = year;\n"
                    "  rec.autumn_v = autumn;\n"
                    "  rec.diff_v = (int16_t)(uint8_t)score_difficulty_byte;\n"
                    "  rec.score = calculate_endgame_score(0);\n"
                    "  rec.report_result = get_endgame_report_result(1, &rank_result);\n"
                    "  rec.result_copy = rank_result;\n"
                    "  display_endgame_report(rec.name);\n"
                    "}",
                )
            )
            modified = True
        if base == "ovl_06_independence_congress":
            # Convert 32-bit seg:off sprite handles cleanly via dos_far_ptr_from_u32 / dos_ptr_to_seg.
            txt = (
                "extern uint16_t dos_ptr_to_seg(const void *);\n"
                + txt.replace(
                    "static inline struct Ov06SpriteHeader far *ov06_sprite_ptr(uint32_t address) { return (struct Ov06SpriteHeader far *)(uintptr_t)address; }",
                    "static inline struct Ov06SpriteHeader far *ov06_sprite_ptr(uint32_t address) { return (struct Ov06SpriteHeader far *)dos_far_ptr_from_u32(address); }",
                )
                .replace(
                    "static inline uint16_t ov06_sprite_segment(struct Ov06SpriteHeader far *sprite) { return (uint16_t)((uintptr_t)sprite >> 16); }",
                    "static inline uint16_t ov06_sprite_segment(struct Ov06SpriteHeader far *sprite) { return dos_ptr_to_seg(sprite); }",
                )
            )
            modified = True
        if base == "ovl_09_status_panel":
            # Pass full 16-bit VGA_SCREEN_WIDTH (320), not truncated (uint8_t)320 == 64!
            txt = txt.replace(
                "draw_rect_outline(240, 49, (uint8_t)VGA_SCREEN_WIDTH, 0, VGA_SCREEN_HEIGHT,",
                "draw_rect_outline(240, 49, VGA_SCREEN_WIDTH, 0, VGA_SCREEN_HEIGHT,",
            )
            modified = True
        if base == "ovl_18_trade_route_editor":
            txt = (
                "extern uint16_t dos_ptr_to_seg(const void *);\n"
                "extern uint16_t dos_ptr_to_off(const void *);\n"
                + txt.replace(
                    "static struct RouteFontHeader * route_font = 0;",
                    "#define route_font ((struct RouteFontHeader *)dos_hal_read_far_slot(0x089Eu))",
                )
                .replace(
                    "dialog_offset = (uint16_t)(uint32_t)(uintptr_t)opened;",
                    "dialog_offset = dos_ptr_to_off(opened);",
                )
                .replace(
                    "dialog_segment = (uint16_t)((uint32_t)(uintptr_t)opened >> 16);",
                    "dialog_segment = dos_ptr_to_seg(opened);",
                )
                .replace(
                    "value = (int16_t)(uint16_t)((uint32_t)(uintptr_t)opened >> 16);",
                    "value = (int16_t)dos_ptr_to_seg(opened);",
                )
                .replace(
                    "segment_word = (uint16_t)((uint32_t)(uintptr_t)port_name >> 16);",
                    "segment_word = dos_ptr_to_seg(port_name);",
                )
                .replace(
                    "(uint16_t)(uint32_t)(uintptr_t)port_name",
                    "dos_ptr_to_off(port_name)",
                )
            )
            modified = True
        if base == "ovl_29_diagnostics":
            # Avoid jumping to 16-bit DOS callback addresses stored in DS during fatal error reporting.
            txt = (
                txt.replace(
                    "if (/* @casm order=rtl */ ovl29_cleanup_callback != 0) ovl29_cleanup_callback();",
                    "(void)ovl29_cleanup_callback;",
                )
                .replace(
                    "if (/* @casm order=rtl */ ovl29_final_callback != 0) ovl29_final_callback();",
                    "(void)ovl29_final_callback;",
                )
            )
            modified = True
        if base == "ovl_22_colonizopedia":
            # Avoid 32-bit truncation of far string pointers in pedia_format_entry & pedia sort,
            # and place pedia_show_woodcut's palette[768] in free upper DGROUP (SS:0xF000).
            txt = (
                "extern uint8_t g_dos_ds[65536];\n"
                + txt.replace(
                    "    uint32_t text = (uint32_t)(uintptr_t)find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + array_offset)));\n"
                    "#endif\n"
                    "#ifdef __CASM__\n"
                    "    (/* @casm order=rtl */ pedia_copy_far_string((uint16_t)destination, dos_get_ds(), (uint16_t)text, (uint16_t)(text >> 16)));\n"
                    "#else\n"
                    "    pedia_copy_far_string((uint16_t)(uintptr_t)destination, dos_get_ds(), (uint16_t)text, (uint16_t)(text >> 16));",
                    "    uint8_t *text = find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + array_offset)));\n"
                    "#endif\n"
                    "#ifdef __CASM__\n"
                    "    (/* @casm order=rtl */ pedia_copy_far_string((uint16_t)destination, dos_get_ds(), (uint16_t)text, (uint16_t)(text >> 16)));\n"
                    "#else\n"
                    "    crt_far_strcpy(destination, text);",
                )
                .replace(
                    "uint32_t rhs = (uint32_t)(uintptr_t)(find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + 2))));",
                    "uint8_t *rhs = find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + 2)));",
                )
                .replace(
                    "if ((pedia_far_stricmp(find_nth_string_in_buf(*(uint16_t far *)(uintptr_t)casm_make32(pair_segment, pair_offset)), (uint8_t far *)(uintptr_t)rhs)) <= 0) goto next_entry;",
                    "if ((pedia_far_stricmp(find_nth_string_in_buf(*(uint16_t *)dos_make_far_ptr(pair_segment, pair_offset)), rhs)) <= 0) goto next_entry;",
                )
                .replace(
                    "pedia_copy_far_string((uint16_t)(uintptr_t)destination, dos_get_ds(),",
                    "pedia_copy_far_string(casm_native_ptr_to_ds16(destination), dos_get_ds(),",
                )
                .replace(
                    "pedia_load_wood_panel((uint16_t)(uintptr_t)pedia_wood_panel_name,",
                    "pedia_load_wood_panel(casm_native_ptr_to_ds16(pedia_wood_panel_name),",
                )
                .replace(
                    "ov22_save_palette((uint8_t far *)palette);",
                    "ov22_save_palette(g_dos_ds + 0xF000u);",
                )
                .replace(
                    "ov22_fade_palette(1, (uint8_t far *)palette);",
                    "ov22_fade_palette(1, g_dos_ds + 0xF000u);",
                )
                .replace(
                    "woodcut_palette_offset = (uint16_t)(uintptr_t)palette;",
                    "woodcut_palette_offset = 0xF000u;",
                )
                .replace(
                    "ov22_upload_vga_palette_ptr((uint8_t far *)palette);",
                    "ov22_upload_vga_palette_ptr(g_dos_ds + 0xF000u);",
                )
                .replace(
                    "static inline uint8_t *pedia_near_byte_ptr(uint16_t offset) { return (uint8_t *)(uintptr_t)offset; }",
                    "static inline uint8_t *pedia_near_byte_ptr(uint16_t offset) { return g_dos_ds + offset; }",
                )
            )
            modified = True
        if base == "ovl_27_resource_arena":
            # Fix 16-bit stack-contiguous &max_rows descriptor trick + 16-bit calc_array_element_addr truncation
            # when bottom-aligning .PIK images (e.g. COLONY.PIK at y=128..200!).
            txt = txt.replace(
                "    uint32_t addr = (/* @casm form=sub-zero */ ovl27_calc_array_elem_addr(0, row, (uint16_t *)&max_rows));\n"
                "    dst_off = (uint16_t)addr;\n"
                "    dst_seg = (int16_t)(addr >> 16);",
                "    uint32_t byte_off = (uint32_t)(uint16_t)dst_off_arg + (uint32_t)(uint16_t)array_descriptor_word * (uint32_t)(uint16_t)row;\n"
                "    dst_off = (uint16_t)(byte_off & 0xFu);\n"
                "    dst_seg = (int16_t)((uint16_t)dst_seg_arg + (uint16_t)(byte_off >> 4));",
            )
            modified = True
        if base == "ovl_26_save_load_setup":
            # Place local palette[768] in free upper DGROUP (SS:0xF000) so SS:16-bit stack-offset
            # far pointers passed to ovl27_load_resource_table_and_palette & upload_vga_palette match.
            # Also preserve DS-relative offsets for @ORDERS hotkeys (fixes ship badge '!' / 'A'!),
            # menu separators, and save/load filename pointers.
            txt = (
                "extern uint8_t g_dos_ds[65536];\n"
                + txt.replace(
                    "working_value = (uint16_t)(uintptr_t)&palette;",
                    "working_value = 0xF000u;",
                )
                .replace(
                    "dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)",
                    "dos_make_far_ptr(dos_get_ss(), 0xF000u)",
                )
                .replace(
                    "working_value = (uint16_t)(uintptr_t)ovl_24_thunk_1FC4__far_191F_0FC4();",
                    "working_value = casm_native_ptr_to_ds16(ovl_24_thunk_1FC4__far_191F_0FC4());",
                )
                .replace(
                    "(uint16_t)(uintptr_t)menu_separator_a2",
                    "casm_native_ptr_to_ds16(menu_separator_a2)",
                )
                .replace(
                    "(uint16_t)(uintptr_t)menu_separator_a3",
                    "casm_native_ptr_to_ds16(menu_separator_a3)",
                )
                .replace(
                    "write_save_game_far((int16_t)(uintptr_t)filename)",
                    "write_save_game_far((int16_t)casm_native_ptr_to_ds16(filename))",
                )
                .replace(
                    "read_save_game_far((int16_t)(uintptr_t)filename)",
                    "read_save_game_far((int16_t)casm_native_ptr_to_ds16(filename))",
                )
                .replace(
                    "read_save_signature(signature, (int16_t)(uintptr_t)stream)",
                    "read_save_signature(signature, (int16_t)casm_native_ptr_to_ds16(stream))",
                )
                .replace(
                    "read_save_signature(signature, save_stream_offset)",
                    "read_save_signature(signature, (int16_t)casm_native_ptr_to_ds16((void *)save_stream_offset))",
                )
                .replace(
                    "format_save_filename_far((uint16_t)(uintptr_t)filename,",
                    "format_save_filename_far(casm_native_ptr_to_ds16(filename),",
                )
                .replace(
                    "working_value = (uint16_t)(uintptr_t)&filename;",
                    "working_value = casm_native_ptr_to_ds16(&filename);",
                )
                .replace(
                    "working_value = (uint16_t)(uintptr_t)&entry_text;",
                    "working_value = casm_native_ptr_to_ds16(&entry_text);",
                )
                .replace(
                    "find_first_matching_file((uint16_t)(uintptr_t)file_pattern,",
                    "find_first_matching_file(casm_native_ptr_to_ds16(file_pattern),",
                )
                .replace(
                    "draw_display_viewport_inner_1863E((uint16_t)(uintptr_t)resource_key,",
                    "draw_display_viewport_inner_1863E(casm_native_ptr_to_ds16(resource_key),",
                )
            )
            modified = True
        if base == "seg003_ui_input_sprites":
            # Honor array_descriptor parameter in find_free_save_slot_and_write & read_save_slot_records.
            txt = (
                txt.replace(
                    "    (void)array_descriptor;\n\n    while (found == 0) {",
                    "    const int16_t *_desc = (array_descriptor != 0) ? (const int16_t *)casm_native_ds_ptr((uint16_t)array_descriptor) : seg003_reg_descriptor;\n\n    while (found == 0) {",
                )
                .replace(
                    "                seg003_reg_descriptor\n            );\n            int32_t written =",
                    "                _desc\n            );\n            int32_t written =",
                )
                .replace(
                    "    (void)array_descriptor;\n\n    crt_strcpy(filename, seg003_save_filename_template);",
                    "    const int16_t *_desc = (array_descriptor != 0) ? (const int16_t *)casm_native_ds_ptr((uint16_t)array_descriptor) : seg003_reg_descriptor;\n\n    crt_strcpy(filename, seg003_save_filename_template);",
                )
                .replace(
                    "            seg003_reg_descriptor\n        );\n        int32_t read_ok =",
                    "            _desc\n        );\n        int32_t read_ok =",
                )
            )
            modified = True
        if base == "seg004_blit_crt_runtime":
            # Authentic 16-bit DOS behavior: 16-bit DS offsets (including 0/NULL -> DS:0000 "")
            # passed as pointers resolve into g_dos_ds instead of segfaulting on 64-bit.
            def _fix_crt_ptr_fn(m):
                sig, params = m.group(1), m.group(2)
                guards = []
                for p in params.split(","):
                    p = p.strip()
                    if "*" in p:
                        nm = p.split("*")[-1].strip()
                        guards.append(f"    if ((uintptr_t){nm} < 0x10000u) {nm} = g_dos_ds + (uintptr_t){nm};")
                return sig + "\n" + "\n".join(guards) + "\n"
            txt = re.sub(
                r'^((?:uint8_t \*|int16_t |uint16_t )crt_(?:far_)?str[a-z_]*\(([^)]*)\)\s*\{)\n',
                _fix_crt_ptr_fn,
                txt,
                flags=re.M,
            ).replace(
                "while (seg004_bios_motor_flag == 1u) {}",
                "seg004_bios_motor_flag = 0u;",
            )
            modified = True
        new_txt = re.sub(r'\((uint8_t \*)\)0x([0-9a-fA-F]{4})\b', r'(\1)(g_dos_ds + 0x\2u)', txt)
        if new_txt != txt:
            txt = new_txt
            modified = True
        txt, did_live_slots = rewrite_live_ds_ptr_slots(txt)
        if did_live_slots:
            modified = True
        txt, did_raw_ds = rewrite_raw_ds_casts(txt)
        if did_raw_ds:
            modified = True
        txt, did_far = rewrite_far_uintptr_ops(txt)
        if did_far:
            modified = True
        # Pack all module-local DOS structs to 1-byte alignment (matching 16-bit Borland C)
        # AFTER all #include lines so standard headers and CrtStream stay naturally aligned.
        if "struct " in txt:
            inc_matches = list(re.finditer(r'^[ \t]*#[ \t]*include[^\n]*\n', txt, flags=re.M))
            if inc_matches:
                pos = inc_matches[-1].end()
                txt = txt[:pos] + "#pragma pack(push, 1)\n" + txt[pos:] + "\n#pragma pack(pop)\n"
            else:
                txt = "#pragma pack(push, 1)\n" + txt + "\n#pragma pack(pop)\n"
            modified = True
        if modified:
            src_to_compile = os.path.join(OUT_DIR, base + "_bound.c")
            with open(src_to_compile, "w") as f:
                f.write(txt)
        cc_bin = "emcc" if WASM_MODE else "cc"
        cmd = [
            cc_bin, "-std=c99", "-O1", "-fno-common", "-fno-strict-aliasing",
            "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unused-function",
            "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-label",
            "-Wno-sign-compare", "-Wno-incompatible-library-redeclaration",
            "-Wno-incompatible-pointer-types",
            "-DNATIVE39_BUILD",
            *([ ] if WASM_MODE else ["-g"]),
            *shlex.split(os.environ.get("EXTRA_CFLAGS", "-DCOL_PATCH_ALL")),
            "-include", packed_hdr,
            f"-I{os.path.join(DECOMP_ROOT, 'src/overlays')}",
            f"-I{os.path.join(DECOMP_ROOT, 'src/defs')}",
            "-c", src_to_compile, "-o", obj,
        ]
        r = subprocess.run(cmd, capture_output=True, text=True)
        return base, r.returncode, r.stderr

    with ThreadPoolExecutor(max_workers=8) as ex:
        results = list(ex.map(build, srcs))
    fails = [r for r in results if r[1] != 0]
    if fails:
        for b, rc, err in fails:
            print(f"FAIL {b}:\n{err}", file=sys.stderr)
        sys.exit(1)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    obj_dir = os.path.join(OUT_DIR, "obj")
    if "--compile" in sys.argv or not os.path.isdir(obj_dir):
        compile_37_modules(obj_dir)

    obj_paths = sorted(glob.glob(os.path.join(obj_dir, "*.o")))
    defined, defined_in, unresolved = scan_objects(obj_paths)

    srcs = sorted(
        glob.glob(os.path.join(DECOMP_ROOT, "src/resident/*.c"))
        + glob.glob(os.path.join(DECOMP_ROOT, "src/overlays/*.c"))
    )
    srcs = [s for s in srcs if "seg006_" not in s and "seg007_" not in s]
    all_c_and_h = srcs + [os.path.join(DECOMP_ROOT, "src/overlays/overlay_stubs.h")]
    bad_structs = find_struct_pointer_types(all_c_and_h)

    # 1. Parse all definitions, signatures, DS offsets, stubs, thunks
    is_func = set()
    ext_sigs = {}        # name -> (ret, params)
    def_sigs = {}        # name -> (ret, params)
    stub_reg_args = {}   # name -> list of reg names e.g. ['bx', 'ax']
    def_reg_args = {     # Known resident reg-args where @casm-func comment is absent in portable #else
        "blit_rect_between_buffers": ["bx", "dx", "ax"],
        "copy_huge_memory_block": ["bx", "dx", "ax"],
        "write_to_file_handle": ["bx", "dx", "ax"],
        "render_unit_tile_parts": ["dx", "bx", "ax"],
        "render_unit_tile": ["bx", "dx", "ax"],
        "render_tribe_tile": ["bx", "dx", "ax"],
        "render_colony_tile": ["bx", "dx", "ax"],
        "load_and_draw_image": ["bx", "ax", "dx"],
        "draw_sprite_clipped": ["ax", "dx", "bx"],
        "draw_sprite_scaled": ["ax", "dx", "bx"],
        "blit_sprite_clipped": ["ax", "dx", "bx"],
        "blit_sprite_scaled": ["ax", "dx", "bx"],
        "render_font_string": ["ax", "dx", "bx"],
        "fill_rect_solid": ["ax", "dx", "bx"],
        "draw_scrollbar": ["ax", "dx", "bx"],
        "scrollbar_hit_test": ["ax", "dx", "bx"],
        "calc_text_layout_spacing": ["ax", "dx", "bx"],
        "clip_rect_to_viewport": ["ax", "dx", "bx"],
        "draw_hline_clipped": ["ax", "dx", "bx"],
        "draw_vline_clipped": ["ax", "dx", "bx"],
        "draw_rect_outline": ["ax", "dx", "bx"],
        "replace_color_in_sprite": ["ax", "dx", "bx"],
        "find_free_save_slot_and_write": ["ax", "dx", "bx"],
        "read_save_slot_records": ["ax", "dx", "bx"],
        "set_font_colors": ["ax", "dx", "bx"],
        "set_tile_flag_and_assign_unit": ["ax", "dx", "bx"],
        "explore_tiles_around_unit": ["ax", "dx", "bx"],
        "set_vga_palette_range": ["ax", "dx"],
        "write_pixel_at_coords": ["bx"],
        "format_number_to_buf": ["dx", "ax"],
    }
    data_decl = {}       # name -> (type_str, dims_str, is_ptr, struct_name)
    ds_addr = dict(KNOWN_DS_OFFSETS)
    c_only_srcs = [s for s in all_c_and_h if s.endswith(".c") and "seg006_" not in s and "seg007_" not in s]
    _, extra_collision_ds = find_ds_symbol_collisions(c_only_srcs)
    ds_addr.update(extra_collision_ds)
    stub_lin = {}        # name -> linear_addr (seg*16 + off)
    ovl_stub_local = {}  # name -> (ovl_num, off)
    cfunc_by_label = {}
    cfunc_by_ovl_off = {}
    cfunc_by_lin = {}
    ovl_thunk_target_lin = {}  # (ovl_num, off) -> target_linear_addr

    for p in all_c_and_h:
        txt = open(p, errors="replace").read()
        txt_active = strip_inactive_casm_ifdefs(txt)
        om = re.search(r'ovl_(\d+)_', os.path.basename(p))
        ovl_num = int(om.group(1)) if om else None

        # Extern function declarations + signatures
        for m in re.finditer(r'extern\s+([A-Za-z_][^;{}=]*?)\b([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;{}]*)\)\s*;', txt_active, re.S):
            ret_s, nm, ps = m.group(1), m.group(2), m.group(3)
            is_func.add(nm)
            ext_sigs.setdefault(nm, (parse_ret(ret_s), parse_params(ps)))

        # Function definitions + signatures (sync with generated *_bound.c so widened uint16_t ABIs match!)
        if p.endswith(".c"):
            bound_p = os.path.join(OUT_DIR, os.path.splitext(os.path.basename(p))[0] + "_bound.c")
            def_txt = open(bound_p, errors="replace").read() if os.path.isfile(bound_p) else txt_active
            def_txt = strip_inactive_casm_ifdefs(def_txt)
            for m in re.finditer(r'^([A-Za-z_][A-Za-z0-9_\s\*]*?)\b([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;{}]*)\)\s*\{', def_txt, re.M):
                ret_s, nm, ps = m.group(1), m.group(2), m.group(3)
                if nm in defined and nm not in ("if", "for", "while", "switch"):
                    def_sigs[nm] = (parse_ret(ret_s), parse_params(ps))

        # Extern data declarations
        for m in re.finditer(r'extern\s+([^;{}=()]+?)\b([A-Za-z_][A-Za-z0-9_]*)\s*((?:\[[^\]]*\])*)\s*;', txt):
            ty, nm, dims = m.group(1).strip(), m.group(2), m.group(3)
            is_ptr = ('*' in ty) and not dims
            sm = re.search(r'\bstruct\s+([A-Za-z0-9_]+)', ty)
            data_decl.setdefault(nm, (ty, dims, is_ptr, sm.group(1) if sm else None))

        # Function pointer externs
        for m in re.finditer(r'extern\s+[^;{}=]*?\(\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*\([^;{}]*\)\s*;', txt, re.S):
            data_decl.setdefault(m.group(1), ("void *", "", True, None))

        # @casm-mem & DS:0xXXXX comments
        for m in re.finditer(
            r'/\*\s*@casm-mem\b(.*?)\*/\s*extern\s+[^;]*?(?:\(\s*\*\s*)?\b([A-Za-z_][A-Za-z0-9_]*)\s*(?:\)\s*\([^;]*\)|(?:\[[^\]]*\])*)\s*;',
            txt, re.S
        ):
            am = re.search(r'\baddr=(0x[0-9a-fA-F]+)', m.group(1))
            if am:
                ds_addr[m.group(2)] = int(am.group(1), 16)
        for m in re.finditer(r'extern\s+[^;]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])*\s*;[ \t]*/\*[^\n]*DS:(0x[0-9a-fA-F]+)', txt):
            ds_addr.setdefault(m.group(1), int(m.group(2), 16))

        # @casm-stub
        for m in re.finditer(r'/\*\s*@casm-stub\b(.*?)\*/\s*extern\s+[^;]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\(', txt, re.S):
            meta, nm = m.group(1), m.group(2)
            rm = re.search(r'\breg-args=([a-z,]+)', meta)
            if rm:
                stub_reg_args.setdefault(nm, rm.group(1).split(","))
            am = re.search(r'\baddr=(0x[0-9a-fA-F]+):(0x[0-9a-fA-F]+)', meta)
            if am:
                stub_lin[nm] = int(am.group(1), 16) * 16 + int(am.group(2), 16)
            else:
                am2 = re.search(r'\baddr=(0x[0-9a-fA-F]+)\s+seg=(0x[0-9a-fA-F]+)', meta)
                if am2 and ovl_num is not None and int(am2.group(2), 16) == 0:
                    ovl_stub_local[nm] = (ovl_num, int(am2.group(1), 16))

        for m in re.finditer(r'extern\s+[^;]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*;[ \t]*/\*[^\n]*?(0x[0-9a-fA-F]+):(0x[0-9a-fA-F]+)', txt):
            stub_lin.setdefault(m.group(1), int(m.group(2), 16) * 16 + int(m.group(3), 16))

        # @casm-func, @casm-thunk, @casm-pad
        if p.endswith(".c"):
            cur_off = None
            for m in re.finditer(
                r'/\*\s*(@casm-func|@casm-thunk|@casm-pad)\b(.*?)\*/(?:\s*/\*(?!\s*@casm-).*?\*/)*'
                r'(?:\s*(?:static\s+)?[A-Za-z0-9_\s\*]+?\b([A-Za-z_][A-Za-z0-9_]*)\s*\()?',
                txt, re.S
            ):
                kind, meta, cname = m.group(1), m.group(2), m.group(3)
                if kind == "@casm-func":
                    am = re.search(r'\baddr=(0x[0-9a-fA-F]+)\s+seg=(0x[0-9a-fA-F]+)', meta)
                    sm = re.search(r'\bsize=(\d+)', meta)
                    if am and sm:
                        off, seg, sz = int(am.group(1), 16), int(am.group(2), 16), int(sm.group(1))
                        pm = re.search(r'\bpad-after=(\d+)', meta)
                        cur_off = off + sz + (int(pm.group(1)) if pm else 0)
                        if cname and cname in defined:
                            rm = re.search(r'\breg-args=([a-z,]+)', meta)
                            if rm:
                                def_reg_args[cname] = rm.group(1).split(",")
                            lm = re.search(r'\blabel=([A-Za-z0-9_]+)', meta)
                            if lm:
                                cfunc_by_label[lm.group(1)] = cname
                            cfunc_by_label.setdefault(cname, cname)
                            if ovl_num is not None:
                                cfunc_by_ovl_off[(ovl_num, off)] = cname
                            elif seg != 0:
                                cfunc_by_lin[seg * 16 + off] = cname
                elif kind == "@casm-pad" and ovl_num is not None and cur_off is not None:
                    bm = re.search(r'\bbytes=(\d+)', meta)
                    if bm:
                        cur_off += int(bm.group(1))
                elif kind == "@casm-thunk" and ovl_num is not None:
                    am = re.search(r'\baddr=(0x[0-9a-fA-F]+)', meta)
                    if am:
                        cur_off = int(am.group(1), 16)
                    # Check explicit loc_XXXX label if present (exact hex offset!)
                    lm = re.search(r'\blabel=loc_([0-9a-fA-F]{4})\b', meta)
                    if lm:
                        cur_off = int(lm.group(1), 16)
                    tm = re.search(r'\btarget=(0x[0-9a-fA-F]+):(0x[0-9a-fA-F]+)', meta)
                    if tm and cur_off is not None:
                        t_lin = int(tm.group(1), 16) * 16 + int(tm.group(2), 16)
                        ovl_thunk_target_lin[(ovl_num, cur_off)] = t_lin
                        cur_off += 5

            if ovl_num is None:
                for m in re.finditer(
                    r'/\*[^/]*?\b(0x[0-9a-fA-F]{4,5})\b[^/]*?\*/\s*(?:static\s+)?[A-Za-z0-9_\s\*]+?\b([A-Za-z_][A-Za-z0-9_]*)\s*\(',
                    txt, re.S
                ):
                    lin, cname = int(m.group(1), 16), m.group(2)
                    if cname in defined:
                        cfunc_by_lin.setdefault(lin, cname)

    # 2. Scan colonize CASM metadata (100% exact, no EXE needed!)
    lin_to_cfunc = dict(cfunc_by_lin)
    if os.path.isdir(os.path.join(COLONIZE_ROOT, "src")):
        for casm in glob.glob(os.path.join(COLONIZE_ROOT, "src/**/*.casm"), recursive=True):
            txt = open(casm, errors="replace").read()
            for m in re.finditer(r'<(?:mem|struct|array)>\s*<name>([^<]+)</name>\s*<addr>(0x[0-9a-fA-F]+)</addr>', txt, re.S):
                ds_addr.setdefault(m.group(1).strip(), int(m.group(2), 16))
        for casm in glob.glob(os.path.join(COLONIZE_ROOT, "src/routines/*.casm")):
            txt = open(casm, errors="replace").read()
            for m in re.finditer(r'<name>([^<]+)</name>\s*<addr>(0x[0-9a-fA-F]+)</addr>', txt, re.S):
                nm, lin = m.group(1).strip(), int(m.group(2), 16)
                if nm in defined:
                    lin_to_cfunc.setdefault(lin, nm)

    # Parse overlay_stubs.casm <func-stub> using linear addresses + exact VROOMM/resident notes!
    ostubs_path = os.path.join(COLONIZE_ROOT, "src/overlays/overlay_stubs.casm")
    if os.path.isfile(ostubs_path):
        ostubs = open(ostubs_path, errors="replace").read()
        for m in re.finditer(
            r'<func-stub>\s*<name>([^<]+)</name>\s*<addr>(0x[0-9a-fA-F]+):(0x[0-9a-fA-F]+)</addr>(.*?)</func-stub>',
            ostubs, re.S
        ):
            name, seg, off, body = m.group(1).strip(), int(m.group(2), 16), int(m.group(3), 16), m.group(4)
            lin = seg * 16 + off
            stub_lin.setdefault(name, lin)
            base = name.split("__far_")[0]
            if base in cfunc_by_label:
                lin_to_cfunc[lin] = cfunc_by_label[base]
            elif name in defined:
                lin_to_cfunc[lin] = name
            else:
                # Exact VROOMM payload note!
                vm = re.search(r'VROOMM module (\d+) payload \+(0x[0-9a-fA-F]+); resident thunk (0x[0-9a-fA-F]+)', body)
                if vm:
                    ov, poff, tlin = int(vm.group(1)), int(vm.group(2), 16), int(vm.group(3), 16)
                    if (ov, poff) in cfunc_by_ovl_off:
                        lin_to_cfunc[lin] = cfunc_by_ovl_off[(ov, poff)]
                        lin_to_cfunc[tlin] = cfunc_by_ovl_off[(ov, poff)]
                # Exact Indexed resident entry note!
                rm = re.search(r'Indexed resident entry (0x[0-9a-fA-F]+)', body)
                if rm:
                    rlin = int(rm.group(1), 16)
                    if rlin in lin_to_cfunc:
                        lin_to_cfunc[lin] = lin_to_cfunc[rlin]

    # 3. Partition all unresolved symbols
    ds_direct = {}
    ptr_slots = {}
    host_data = []
    func_exact_alias = {}
    func_adapters = []
    func_abi_mismatch = []
    func_unmapped = []
    hal_syms = []

    for s in unresolved:
        if s in LIBC_SYMBOLS or s in ("g_dos_ds", "seg004_vga_framebuffer", "crt_streams"):
            continue
        if s.startswith("dos_") or s.startswith("casm_") or "_hal_" in s or s in HAL_OVERRIDE_FUNCS:
            hal_syms.append(s)
            continue

        if s in is_func and s not in data_decl:
            base = s.split("__far_")[0]
            target = None
            if s in EXPLICIT_FUNC_MAP and EXPLICIT_FUNC_MAP[s] in defined:
                target = EXPLICIT_FUNC_MAP[s]
            elif base in cfunc_by_label:
                target = cfunc_by_label[base]
            elif s in stub_lin and stub_lin[s] in lin_to_cfunc:
                target = lin_to_cfunc[stub_lin[s]]
            elif s in ovl_stub_local:
                ov, off = ovl_stub_local[s]
                if (ov, off) in cfunc_by_ovl_off:
                    target = cfunc_by_ovl_off[(ov, off)]
                elif (ov, off) in ovl_thunk_target_lin and ovl_thunk_target_lin[(ov, off)] in lin_to_cfunc:
                    target = lin_to_cfunc[ovl_thunk_target_lin[(ov, off)]]

            if target and target in defined:
                s_sig = ext_sigs.get(s)
                t_sig = def_sigs.get(target)
                s_regs = stub_reg_args.get(s)
                t_regs = def_reg_args.get(target)
                if s_sig and t_sig and sig_abi_equal(s_sig, t_sig, s_regs, t_regs):
                    func_exact_alias[s] = target
                elif s_sig and t_sig:
                    adapter = try_build_adapter(
                        s, s_sig[0], s_sig[1], target, t_sig[0], t_sig[1],
                        defined_in.get(target, ""), s_regs=s_regs, t_regs=t_regs,
                    )
                    if adapter:
                        func_adapters.append((s, target, adapter))
                    else:
                        func_abi_mismatch.append((s, s_sig, target, t_sig))
                        func_unmapped.append(s)
                else:
                    func_exact_alias[s] = target
            else:
                func_unmapped.append(s)
            continue

        ty, dims, is_ptr, sname = data_decl.get(s, ("uint8_t", "", False, None))
        if s in HOST_ONLY_DATA or (sname in bad_structs) or s not in ds_addr:
            host_data.append(s)
        elif is_ptr:
            ptr_slots.setdefault(ds_addr[s], []).append(s)
        else:
            ds_direct[s] = ds_addr[s]

    # 4. Emit gen_ds_layout.S
    if WASM_MODE:
        ds_lines = [
            "/* Auto-generated by tools/gen_native39.py (--wasm) — DO NOT HAND-EDIT. */",
            '.section .data.g_dos_ram,"",@',
            ".globl g_dos_ram",
            ".p2align 4",
            "g_dos_ram:",
            "    .skip 0x100000",
            ".size g_dos_ram, 0x100000",
            "",
            ".globl g_dos_ds",
            ".set g_dos_ds, g_dos_ram + 0x237E0",
            ".globl seg004_vga_framebuffer",
            ".set seg004_vga_framebuffer, g_dos_ram + 0xA0000",
            ".globl crt_streams",
            ".set crt_streams, g_dos_ds + 0xEC00",
            "",
            "/* Direct DS byte-offset aliases (exact 16-bit DOS DGROUP layout) */",
        ]
    else:
        ds_lines = [
            "/* Auto-generated by tools/gen_native39.py — DO NOT HAND-EDIT. */",
            ".section __DATA,__data" if platform.system() == "Darwin" else ".section .bss",
            f".globl {SYM_PREFIX}g_dos_ram",
            ".p2align 4",
            f"{SYM_PREFIX}g_dos_ram:",
            "    .space 0x100000",
            "",
            f".globl {SYM_PREFIX}g_dos_ds",
            f".set {SYM_PREFIX}g_dos_ds, {SYM_PREFIX}g_dos_ram + 0x237E0",
            f".globl {SYM_PREFIX}seg004_vga_framebuffer",
            f".set {SYM_PREFIX}seg004_vga_framebuffer, {SYM_PREFIX}g_dos_ram + 0xA0000",
            f".globl {SYM_PREFIX}crt_streams",
            f".set {SYM_PREFIX}crt_streams, {SYM_PREFIX}g_dos_ds + 0xEC00",
            "",
            "/* Direct DS byte-offset aliases (exact 16-bit DOS DGROUP layout) */",
        ]
    _extra = os.environ.get("EXTRA_CFLAGS", "-DCOL_PATCH_ALL")
    relocate_units = any(k in _extra for k in (
        "COL_PATCH_ALL", "COL_PATCH_LIMITS",
        "COL_PATCH_EXPANDED_NATION_UNIT_CAP", "COL_PATCH_EXPANDED_UNIT_LIMIT",
    ))
    for s in sorted(ds_direct):
        off = ds_direct[s]
        if relocate_units and 0x3144 <= off <= 0x315F:
            off = 0xA900 + (off - 0x3144)
        ds_lines.append(f".globl {SYM_PREFIX}{s}")
        ds_lines.append(f".set {SYM_PREFIX}{s}, {SYM_PREFIX}g_dos_ds + 0x{off:04X}")

    ds_lines.append("")
    ds_lines.append("/* Shared host pointer slots grouped by DOS DS address */")
    ds_lines.append(".p2align 2" if WASM_MODE else ".p2align 3")
    for off in sorted(ptr_slots):
        slot = f"{SYM_PREFIX}g_dos_ptr_slot_{off:04X}"
        ds_lines.append(f".globl {slot}")
        ds_lines.append(f"{slot}:")
        ds_lines.append("    .long 0" if WASM_MODE else "    .quad 0")
        if WASM_MODE:
            ds_lines.append(f".size {slot}, 4")
        for s in sorted(ptr_slots[off]):
            ds_lines.append(f".globl {SYM_PREFIX}{s}")
            ds_lines.append(f".set {SYM_PREFIX}{s}, {slot}")

    with open(os.path.join(OUT_DIR, "gen_ds_layout.S"), "w") as f:
        f.write("\n".join(ds_lines) + "\n")

    # 5. Emit gen_thunk_dispatch.S (native) or gen_thunk_dispatch.c (wasm)
    if WASM_MODE:
        def _c_ty(k):
            return {"V": "void", "I8": "int8_t", "U8": "uint8_t", "I16": "int16_t",
                    "U16": "uint16_t", "I32": "int32_t", "U32": "uint32_t", "P": "void *"}.get(k, "int16_t")
        td_lines = [
            "/* Auto-generated exact cross-module C forwarders for wasm32. */",
            "#include <stdint.h>",
            "#include <stddef.h>",
            "",
        ]
        declared_tgts = set()
        for s in sorted(func_exact_alias):
            tgt = func_exact_alias[s]
            t_sig = def_sigs.get(tgt) or ext_sigs.get(s) or ("I16", [])
            if tgt not in declared_tgts:
                tr, tp = t_sig
                t_params = ", ".join(f"{_c_ty(k)}" for k in tp) if tp else "void"
                td_lines.append(f"extern {_c_ty(tr)} {tgt}({t_params});")
                declared_tgts.add(tgt)
        td_lines.append("")
        for s in sorted(func_exact_alias):
            tgt = func_exact_alias[s]
            s_sig = ext_sigs.get(s) or def_sigs.get(tgt) or ("I16", [])
            t_sig = def_sigs.get(tgt) or s_sig
            sr, sp = s_sig
            tr, tp = t_sig
            s_params = ", ".join(f"{_c_ty(k)} a{i}" for i, k in enumerate(sp)) if sp else "void"
            call_args = []
            for i, tk in enumerate(tp):
                if i < len(sp):
                    sk = sp[i]
                    if tk == "P" and sk != "P":
                        call_args.append(f"(void *)(uintptr_t)a{i}")
                    elif tk != "P" and sk == "P":
                        call_args.append(f"({_c_ty(tk)})(uintptr_t)a{i}")
                    else:
                        call_args.append(f"({_c_ty(tk)})a{i}")
                else:
                    call_args.append("0")
            c_call = f"{tgt}({', '.join(call_args)})"
            if sr == "V":
                td_lines.append(f"void {s}({s_params}) {{ {c_call}; }}")
            elif tr == "V":
                td_lines.append(f"{_c_ty(sr)} {s}({s_params}) {{ {c_call}; return 0; }}")
            else:
                cast = f"({_c_ty(sr)})(uintptr_t)" if ((sr == "P") != (tr == "P")) else f"({_c_ty(sr)})"
                td_lines.append(f"{_c_ty(sr)} {s}({s_params}) {{ return {cast}({c_call}); }}")
        with open(os.path.join(OUT_DIR, "gen_thunk_dispatch.c"), "w") as f:
            f.write("\n".join(td_lines) + "\n")
    else:
        th_lines = [
            "/* Auto-generated ABI-exact cross-module function aliases. */",
            ".text",
        ]
        for s in sorted(func_exact_alias):
            th_lines.append(f".globl {SYM_PREFIX}{s}")
            th_lines.append(f".set {SYM_PREFIX}{s}, {SYM_PREFIX}{func_exact_alias[s]}")
        with open(os.path.join(OUT_DIR, "gen_thunk_dispatch.S"), "w") as f:
            f.write("\n".join(th_lines) + "\n")

    # 6. Emit gen_thunk_adapters.c (type-safe C adapters for _words/near/I32/reg-ABI)
    ad_lines = [
        "/* Auto-generated ABI adapters (far (off,seg) <-> ptr, near <-> ptr, I32 <-> (lo,hi), reg-ABI). */",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "",
        "extern uint8_t g_dos_ram[0x100000];",
        "extern uint8_t g_dos_ds[65536];",
        "extern uint8_t *dos_make_far_ptr(uint16_t seg, uint16_t off);",
        "extern uint8_t *dos_far_ptr_from_u32(uint32_t v);",
        "extern uint16_t casm_native_ptr_to_ds16(const void *p);",
        "extern uint16_t dos_ptr_to_seg(const void *p);",
        "extern uint16_t dos_ptr_to_off(const void *p);",
        "extern uint32_t dos_ptr_to_far32(const void *p);",
        "extern int16_t seg001_reg_ax, seg001_reg_dx, seg001_reg_bx, seg001_reg_cx;",
        "extern uint16_t seg003_reg_ax, seg003_reg_dx, seg003_reg_bx, seg003_reg_cx;",
        "extern uint8_t *seg003_reg_text;",
        "extern int16_t *seg003_reg_descriptor;",
        "extern void *seg003_reg_stream;",
        "",
        "extern uint8_t *casm_native_ds_ptr(uint16_t off);",
        "static inline void *dos_near_ptr(uint16_t off) {",
        "    return off ? (void *)casm_native_ds_ptr(off) : NULL;",
        "}",
        "",
    ]
    for s, tgt, code in sorted(func_adapters, key=lambda x: x[0]):
        ad_lines.append(f"/* {s} -> {tgt} */")
        ad_lines.append(code)
    with open(os.path.join(OUT_DIR, "gen_thunk_adapters.c"), "w") as f:
        f.write("\n".join(ad_lines) + "\n")

    # 7. Emit gen_host_globals.c
    hg_lines = [
        "/* Auto-generated host storage & DS hydration — DO NOT HAND-EDIT. */",
        "#include <stdint.h>",
        "#include <stddef.h>",
        "#include <string.h>",
        '#include "overlay_stubs.h"',
        "",
        "extern uint8_t g_dos_ram[0x100000];",
        "extern uint8_t g_dos_ds[65536];",
        "",
        "struct BuildingRecord BuildingRecord[42];",
        "struct UnitTypeTable UnitTypeTable[28];",
        "struct CombatTerrainCost seg001_combat_terrain_cost[29];",
        "uint8_t *seg001_map_layer_a = NULL;",
        "uint8_t *seg001_map_layer_b = NULL;",
        "uint8_t *seg001_map_layer_c = NULL;",
        "uint8_t *seg001_map_layer_d = NULL;",
        "int16_t seg001_reg_ax = 0, seg001_reg_dx = 0, seg001_reg_bx = 0, seg001_reg_cx = 0;",
        "uint16_t seg003_reg_ax = 0, seg003_reg_dx = 0, seg003_reg_bx = 0, seg003_reg_cx = 0;",
        "int16_t *seg003_reg_descriptor = NULL;",
        "struct CrtStream *seg003_reg_stream = NULL;",
        "uint8_t *seg003_reg_text = NULL;",
        "",
    ]
    emitted_host = set(HOST_ONLY_DATA)
    for s in sorted(host_data):
        if s in emitted_host:
            continue
        hg_lines.append(f"uint8_t {s}[4096] __attribute__((aligned(8)));")
        emitted_host.add(s)

    hg_lines += [
        "",
        "static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }",
        "",
        "void dos_hal_hydrate_host_structs(void) {",
        "    int i;",
        "    for (i = 0; i < 42; ++i) {",
        "        const uint8_t *r = g_dos_ds + 0x8F82u + (unsigned)i * 12u;",
        "        BuildingRecord[i] = (struct BuildingRecord){rd16(r), r[2], r[3], r[4], (int8_t)r[6], (int8_t)r[7], r[8], rd16(r + 10)};",
        "    }",
        "    for (i = 0; i < 28; ++i) {",
        "        const uint8_t *r = g_dos_ds + 0x8EA2u + (unsigned)i * 8u;",
        "        UnitTypeTable[i] = (struct UnitTypeTable){rd16(r), rd16(r + 2), (int16_t)rd16(r + 4)};",
        "    }",
        "    for (i = 0; i < 29; ++i) {",
        "        seg001_combat_terrain_cost[i].cost = g_dos_ds[0x2F77u + (unsigned)i * 16u];",
        "    }",
        "    {",
        "        uint32_t p0 = rd16(g_dos_ds + 0x015Cu) + 16u * rd16(g_dos_ds + 0x015Eu);",
        "        uint32_t p1 = rd16(g_dos_ds + 0x0160u) + 16u * rd16(g_dos_ds + 0x0162u);",
        "        uint32_t p2 = rd16(g_dos_ds + 0x0164u) + 16u * rd16(g_dos_ds + 0x0166u);",
        "        uint32_t p3 = rd16(g_dos_ds + 0x0168u) + 16u * rd16(g_dos_ds + 0x016Au);",
        "        if (p0 && p0 < 0xF0000u) seg001_map_layer_a = g_dos_ram + p0;",
        "        if (p1 && p1 < 0xF0000u) seg001_map_layer_b = g_dos_ram + p1;",
        "        if (p2 && p2 < 0xF0000u) seg001_map_layer_c = g_dos_ram + p2;",
        "        if (p3 && p3 < 0xF0000u) seg001_map_layer_d = g_dos_ram + p3;",
        "    }",
        "}",
    ]
    with open(os.path.join(OUT_DIR, "gen_host_globals.c"), "w") as f:
        f.write("\n".join(hg_lines) + "\n")

    # 8. Emit gen_unmapped_stubs.c
    us_lines = [
        "/* Auto-generated diagnostic traps for remaining unmapped functions. */",
        "#include <stdio.h>",
        "#include <stdint.h>",
        "",
        "static intptr_t native39_unmapped_trap(const char *name) {",
        "    static int count = 0;",
        '    if (++count <= 80) fprintf(stderr, "[native39] UNMAPPED CALL #%d: %s\\n", count, name);',
        "    return 0;",
        "}",
        "",
    ]
    for s in sorted(func_unmapped):
        us_lines.append(f'intptr_t {s}(void) {{ return native39_unmapped_trap("{s}"); }}')
    with open(os.path.join(OUT_DIR, "gen_unmapped_stubs.c"), "w") as f:
        f.write("\n".join(us_lines) + "\n")

    total_f = len(func_exact_alias) + len(func_adapters) + len(func_unmapped)
    print(f"=== native39 ABI-safe zero-hack binder summary ===")
    print(f"  Object files scanned:     {len(obj_paths)} (defined={len(defined)})")
    print(f"  DS direct .set aliases:   {len(ds_direct)}")
    print(f"  Shared DS pointer slots:  {len(ptr_slots)} slots ({sum(len(v) for v in ptr_slots.values())} aliases)")
    print(f"  Host-only/non-DOS data:   {len(host_data)}")
    print(f"  ABI-exact func .set:      {len(func_exact_alias)}")
    print(f"  ABI-adapted C wrappers:   {len(func_adapters)}")
    print(f"  ABI-mismatch (flagged):   {len(func_abi_mismatch)}")
    print(f"  Unmapped funcs (traps):   {len(func_unmapped)} / {total_f}")
    print(f"  HAL primitives expected:  {len(hal_syms)}")
    if func_abi_mismatch:
        print("\nFlagged ABI mismatches (first 20):")
        for s, ss, t, ts in func_abi_mismatch[:20]:
            print(f"  {s}{ss} -> {t}{ts}")


if __name__ == "__main__":
    main()
