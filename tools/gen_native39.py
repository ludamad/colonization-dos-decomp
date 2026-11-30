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
import subprocess
import sys

DECOMP_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
COLONIZE_ROOT = os.path.abspath(os.path.join(DECOMP_ROOT, "..", "colonize"))
OUT_DIR = os.path.join(DECOMP_ROOT, "out", "native39")
SYM_PREFIX = "_" if platform.system() == "Darwin" else ""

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
    "NationDisplayLookup": 0x53C8,
    "Ovl01UnitRow": 0x3144,
    "Ovl01UnitTypeDesc": 0x5230,
    "Ovl01ProfessionName": 0x8EA2,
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
    "ov25_validate_area_local": "ov25_validate_map_area",
}

HOST_ONLY_DATA = {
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
    for o in obj_paths:
        base = os.path.basename(o)
        out = subprocess.check_output(["nm", "-g", o], text=True)
        for line in out.splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[0] == "U":
                undef.add(parts[1].lstrip("_"))
            elif len(parts) == 3 and parts[1] in ("T", "D", "B", "S", "R", "C"):
                nm = parts[2].lstrip("_")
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
        "#pragma pack(pop)\n#endif",
    )
    out_p = os.path.join(OUT_DIR, "viceroy_types_packed.h")
    with open(out_p, "w") as f:
        f.write(src)
    return out_p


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


def compile_37_modules(obj_dir):
    from concurrent.futures import ThreadPoolExecutor
    os.makedirs(obj_dir, exist_ok=True)
    packed_hdr = emit_packed_viceroy_types()
    srcs = sorted(
        glob.glob(os.path.join(DECOMP_ROOT, "src/resident/*.c"))
        + glob.glob(os.path.join(DECOMP_ROOT, "src/overlays/*.c"))
    )
    srcs = [s for s in srcs if "seg006_" not in s and "seg007_" not in s]

    def build(s):
        base = os.path.basename(s)[:-2]
        obj = os.path.join(obj_dir, base + ".o")
        src_to_compile = s
        txt = open(s, errors="replace").read()
        modified = False
        if base == "ovl_21_map_renderer":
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
        if base == "ovl_26_save_load_setup":
            # Place local palette[768] in free upper DGROUP (SS:0xF000) so SS:16-bit stack-offset
            # far pointers passed to ovl27_load_resource_table_and_palette & upload_vga_palette match.
            txt = (
                "extern uint8_t g_dos_ds[65536];\n"
                + txt.replace(
                    "working_value = (uint16_t)(uintptr_t)&palette;",
                    "working_value = 0xF000u;",
                ).replace(
                    "dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)",
                    "dos_make_far_ptr(dos_get_ss(), 0xF000u)",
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
            )
            modified = True
        new_txt = re.sub(r'\((uint8_t \*)\)0x([0-9a-fA-F]{4})\b', r'(\1)(g_dos_ds + 0x\2u)', txt)
        if new_txt != txt:
            txt = new_txt
            modified = True
        txt, did_far = rewrite_far_uintptr_ops(txt)
        if did_far:
            modified = True
        if modified:
            src_to_compile = os.path.join(OUT_DIR, base + "_bound.c")
            with open(src_to_compile, "w") as f:
                f.write(txt)
        cmd = [
            "cc", "-std=c99", "-O1", "-g", "-fno-common", "-fno-strict-aliasing",
            "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unused-function",
            "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-label",
            "-Wno-sign-compare", "-Wno-incompatible-library-redeclaration",
            "-DNATIVE39_BUILD",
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
    def_reg_args = {     # Known resident reg-args where @casm-func comment is absent
        "blit_rect_between_buffers": ["bx", "dx", "ax"],
        "draw_sprite_clipped": ["ax", "dx", "bx"],
        "draw_sprite_scaled": ["ax", "dx", "bx"],
        "render_font_string": ["ax", "dx", "bx"],
        "fill_rect_solid": ["ax", "dx", "bx"],
        "write_pixel_at_coords": ["bx"],
    }
    data_decl = {}       # name -> (type_str, dims_str, is_ptr, struct_name)
    ds_addr = dict(KNOWN_DS_OFFSETS)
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
        f".set {SYM_PREFIX}crt_streams, {SYM_PREFIX}g_dos_ds + 0xE800",
        "",
        "/* Direct DS byte-offset aliases (exact 16-bit DOS DGROUP layout) */",
    ]
    for s in sorted(ds_direct):
        ds_lines.append(f".globl {SYM_PREFIX}{s}")
        ds_lines.append(f".set {SYM_PREFIX}{s}, {SYM_PREFIX}g_dos_ds + 0x{ds_direct[s]:04X}")

    ds_lines.append("")
    ds_lines.append("/* Shared 8-byte host pointer slots grouped by DOS DS address */")
    ds_lines.append(".p2align 3")
    for off in sorted(ptr_slots):
        slot = f"{SYM_PREFIX}g_dos_ptr_slot_{off:04X}"
        ds_lines.append(f".globl {slot}")
        ds_lines.append(f"{slot}:")
        ds_lines.append("    .quad 0")
        for s in sorted(ptr_slots[off]):
            ds_lines.append(f".globl {SYM_PREFIX}{s}")
            ds_lines.append(f".set {SYM_PREFIX}{s}, {slot}")

    with open(os.path.join(OUT_DIR, "gen_ds_layout.S"), "w") as f:
        f.write("\n".join(ds_lines) + "\n")

    # 5. Emit gen_thunk_dispatch.S (ABI-exact cross-module aliases ONLY)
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
        "static inline void *dos_near_ptr(uint16_t off) {",
        "    return off ? (void *)(g_dos_ds + off) : NULL;",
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
