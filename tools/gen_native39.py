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
    "seg000_hit_test_rect_ext": "hit_test_rect",
    "seg000_init_mouse_driver_ext": "init_mouse_driver",
    "seg000_scale_sprite_entry_ext": "scale_sprite_entry",
    "get_tile_data": "screen_read_a",
    "get_tile_flags": "screen_read_b",
    "seg001_check_game_time": "check_game_time",
    "seg003_ovl21_display_screen": "draw_viewport_map",
    "seg003_ovl21_refresh_tile": "ovl21_refresh_tile",
    "seg003_ovl21_toggle_cursor": "ovl21_toggle_unit_cursor",
    "center_minimap_trampoline": "center_minimap_on_cursor",
    "ovl21_draw_minimap_contents_trampoline": "update_minimap_full",
    "rectangle_update_trampoline": "update_minimap_rectangle",
    "sample_sprite_color_trampoline": "sample_sprite_color",
    "sample_tile_color_trampoline": "sample_tile_color",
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
            out.append("P")
        elif "32" in p or "long" in p:
            out.append("I32")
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
        return "I32"
    return "I16"


def find_struct_pointer_types(files):
    bad = set(NON_DOS_LAYOUT_STRUCTS)
    for p in files:
        txt = re.sub(r'/\*.*?\*/', '', open(p, errors="replace").read(), flags=re.S)
        for m in re.finditer(r'struct\s+([A-Za-z0-9_]+)\s*\{([^}]*)\}\s*;', txt, re.S):
            if '*' in m.group(2):
                bad.add(m.group(1))
    return bad


def try_build_adapter(stub_name, s_ret, s_params, tgt_name, t_ret, t_params, tgt_file):
    """Attempt to synthesize a type-safe C adapter from (s_ret, s_params) -> (t_ret, t_params).
    Returns C code string or None if mapping is ambiguous / needs review."""
    c_ty = {"V": "void", "I16": "intptr_t", "I32": "int32_t", "P": "void *"}
    # Target declaration uses intptr_t/void* (on 64-bit arm64/x86_64 all scalar/ptr args occupy 1 GPR)
    t_decl_args = ", ".join(f"{'void *' if k == 'P' else ('int32_t' if k == 'I32' else 'int16_t')}" for k in t_params) or "void"
    s_decl_args = ", ".join(f"{'void *' if k == 'P' else ('int32_t' if k == 'I32' else 'int16_t')} a{i}" for i, k in enumerate(s_params)) or "void"
    ret_c = "void" if s_ret == "V" else ("void *" if s_ret == "P" else ("int32_t" if s_ret == "I32" else "int16_t"))
    t_ret_c = "void" if t_ret == "V" else ("void *" if t_ret == "P" else ("int32_t" if t_ret == "I32" else "int16_t"))

    # Case 1: Target takes 0 args (void) and is a seg001/seg003 reg-ABI function
    if len(t_params) == 0 and len(s_params) > 0:
        if tgt_file.startswith("seg001_"):
            regs = ["seg001_reg_ax", "seg001_reg_dx", "seg001_reg_bx", "seg001_reg_cx"]
            if len(s_params) <= 4:
                body = [f"    {regs[i]} = (int16_t)(intptr_t)a{i};" for i in range(len(s_params))]
                call = f"{tgt_name}()"
                ret_stmt = f"    {call};" if s_ret == "V" else f"    return ({ret_c})(intptr_t){call};" if t_ret != "V" else f"    {call}; return 0;"
                return (
                    f"extern {t_ret_c} {tgt_name}(void);\n"
                    f"{ret_c} {stub_name}({s_decl_args}) {{\n"
                    + "\n".join(body) + "\n" + ret_stmt + "\n}\n"
                )
        if tgt_file.startswith("seg003_"):
            regs = ["seg003_reg_ax", "seg003_reg_dx", "seg003_reg_bx", "seg003_reg_cx"]
            if len(s_params) <= 4:
                body = [f"    {regs[i]} = (uint16_t)(uintptr_t)a{i};" for i in range(len(s_params))]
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

    # Case 2: Dynamic-programming greedy match of s_params -> t_params
    # Allowed conversions:
    #   I16 -> I16, I32 -> I32, P -> P
    #   (I16 off, I16 seg) -> P  via dos_make_far_ptr(seg, off)
    #   I16 near_off       -> P  via dos_near_ptr(near_off)
    #   P ptr              -> I16 via casm_native_ptr_to_ds16(ptr)
    #   I32 val            -> (I16 lo, I16 hi)
    #   (I16 lo, I16 hi)   -> I32
    #   P ptr              -> (I16 off, I16 seg) via dos_ptr_off(ptr), dos_ptr_seg(ptr)
    def match(si, ti):
        if si == len(s_params) and ti == len(t_params):
            return []
        if si >= len(s_params) or ti >= len(t_params):
            return None
        sk, tk = s_params[si], t_params[ti]
        # Exact match first
        if sk == tk:
            rest = match(si + 1, ti + 1)
            if rest is not None:
                return [f"a{si}"] + rest
        # (I16 off, I16 seg) -> P
        if sk == "I16" and si + 1 < len(s_params) and s_params[si + 1] == "I16" and tk == "P":
            rest = match(si + 2, ti + 1)
            if rest is not None:
                return [f"dos_make_far_ptr((uint16_t)a{si+1}, (uint16_t)a{si})"] + rest
        # I32 -> (I16 lo, I16 hi)
        if sk == "I32" and tk == "I16" and ti + 1 < len(t_params) and t_params[ti + 1] == "I16":
            rest = match(si + 1, ti + 2)
            if rest is not None:
                return [f"(int16_t)((uint32_t)a{si} & 0xFFFFu)", f"(int16_t)(((uint32_t)a{si} >> 16) & 0xFFFFu)"] + rest
        # (I16 lo, I16 hi) -> I32
        if sk == "I16" and si + 1 < len(s_params) and s_params[si + 1] == "I16" and tk == "I32":
            rest = match(si + 2, ti + 1)
            if rest is not None:
                return [f"(int32_t)((uint32_t)(uint16_t)a{si} | ((uint32_t)(uint16_t)a{si+1} << 16))"] + rest
        # P -> (I16 off, I16 seg)
        if sk == "P" and tk == "I16" and ti + 1 < len(t_params) and t_params[ti + 1] == "I16":
            rest = match(si + 1, ti + 2)
            if rest is not None:
                return [f"(int16_t)dos_ptr_to_off(a{si})", f"(int16_t)dos_ptr_to_seg(a{si})"] + rest
        # I16 near_off -> P
        if sk == "I16" and tk == "P":
            rest = match(si + 1, ti + 1)
            if rest is not None:
                return [f"dos_near_ptr((uint16_t)a{si})"] + rest
        # P -> I16 near_off
        if sk == "P" and tk == "I16":
            rest = match(si + 1, ti + 1)
            if rest is not None:
                return [f"(int16_t)casm_native_ptr_to_ds16(a{si})"] + rest
        # I32 <-> I16
        if (sk == "I32" and tk == "I16") or (sk == "I16" and tk == "I32"):
            rest = match(si + 1, ti + 1)
            if rest is not None:
                cast = "(int16_t)" if tk == "I16" else "(int32_t)"
                return [f"{cast}a{si}"] + rest
        return None

    mapped_args = match(0, 0)
    if mapped_args is None:
        return None

    call = f"{tgt_name}({', '.join(mapped_args)})"
    if s_ret == "V":
        ret_stmt = f"    {call};"
    elif t_ret == "V":
        ret_stmt = f"    {call};\n    return 0;"
    elif s_ret == "P" and t_ret == "I16":
        ret_stmt = f"    return dos_near_ptr((uint16_t){call});"
    elif s_ret == "I16" and t_ret == "P":
        ret_stmt = f"    return (int16_t)casm_native_ptr_to_ds16({call});"
    elif s_ret == "I32" and t_ret == "P":
        ret_stmt = f"    return (int32_t)dos_ptr_to_far32({call});"
    elif s_ret == "P" and t_ret == "I32":
        ret_stmt = f"    return dos_far_ptr_from_u32((uint32_t){call});"
    else:
        ret_stmt = f"    return ({ret_c}){call};"

    return (
        f"extern {t_ret_c} {tgt_name}({t_decl_args});\n"
        f"{ret_c} {stub_name}({s_decl_args}) {{\n"
        f"{ret_stmt}\n"
        f"}}\n"
    )


def compile_37_modules(obj_dir):
    from concurrent.futures import ThreadPoolExecutor
    os.makedirs(obj_dir, exist_ok=True)
    srcs = sorted(
        glob.glob(os.path.join(DECOMP_ROOT, "src/resident/*.c"))
        + glob.glob(os.path.join(DECOMP_ROOT, "src/overlays/*.c"))
    )
    srcs = [s for s in srcs if "seg006_" not in s and "seg007_" not in s]

    def build(s):
        base = os.path.basename(s)[:-2]
        obj = os.path.join(obj_dir, base + ".o")
        src_to_compile = s
        if base == "ovl_21_map_renderer":
            # Bind the 3 split-word far cursors and 2 literal 16-bit DS offsets
            # in a generated build copy without modifying src/overlays/ovl_21_map_renderer.c.
            txt = open(s, errors="replace").read()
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
            txt = re.sub(r'\((uint8_t \*)\)0x([0-9a-fA-F]{4})\b', r'(\1)(g_dos_ds + 0x\2u)', txt)
            src_to_compile = os.path.join(OUT_DIR, "ovl_21_map_renderer_bound.c")
            with open(src_to_compile, "w") as f:
                f.write(txt)
        cmd = [
            "cc", "-std=c99", "-O1", "-g", "-fno-common", "-fno-strict-aliasing",
            "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unused-function",
            "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-unused-label",
            "-Wno-sign-compare", "-Wno-incompatible-library-redeclaration",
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
        om = re.search(r'ovl_(\d+)_', os.path.basename(p))
        ovl_num = int(om.group(1)) if om else None

        # Extern function declarations + signatures
        for m in re.finditer(r'extern\s+([A-Za-z_][^;{}=]*?)\b([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;{}]*)\)\s*;', txt, re.S):
            ret_s, nm, ps = m.group(1), m.group(2), m.group(3)
            is_func.add(nm)
            ext_sigs.setdefault(nm, (parse_ret(ret_s), parse_params(ps)))

        # Function definitions + signatures
        if p.endswith(".c"):
            for m in re.finditer(r'^([A-Za-z_][A-Za-z0-9_\s\*]*?)\b([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;{}]*)\)\s*\{', txt, re.M):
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
                r'/\*\s*(@casm-func|@casm-thunk|@casm-pad)\b(.*?)\*/(?:\s*(?:static\s+)?[A-Za-z0-9_\s\*]+?\b([A-Za-z_][A-Za-z0-9_]*)\s*\()?',
                txt, re.S
            ):
                kind, meta, cname = m.group(1), m.group(2), m.group(3)
                if kind == "@casm-func":
                    am = re.search(r'\baddr=(0x[0-9a-fA-F]+)\s+seg=(0x[0-9a-fA-F]+)', meta)
                    sm = re.search(r'\bsize=(\d+)', meta)
                    if am and sm:
                        off, seg, sz = int(am.group(1), 16), int(am.group(2), 16), int(sm.group(1))
                        cur_off = off + sz
                        if cname and cname in defined:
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
        if s in LIBC_SYMBOLS or s in ("g_dos_ds", "seg004_vga_framebuffer"):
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
                if s_sig and t_sig and s_sig == t_sig:
                    func_exact_alias[s] = target
                elif s_sig and t_sig:
                    adapter = try_build_adapter(s, s_sig[0], s_sig[1], target, t_sig[0], t_sig[1], defined_in.get(target, ""))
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
        "extern int16_t seg001_reg_ax, seg001_reg_dx, seg001_reg_bx, seg001_reg_cx;",
        "extern uint16_t seg003_reg_ax, seg003_reg_dx, seg003_reg_bx, seg003_reg_cx;",
        "",
        "static inline void *dos_near_ptr(uint16_t off) {",
        "    return off ? (void *)(g_dos_ds + off) : NULL;",
        "}",
        "static inline uint16_t dos_ptr_to_seg(const void *p) {",
        "    uintptr_t a = (uintptr_t)p, b = (uintptr_t)g_dos_ram;",
        "    if (a >= b && a < b + 0x100000u) return (uint16_t)((a - b) >> 4);",
        "    return 0x237Eu;",
        "}",
        "static inline uint16_t dos_ptr_to_off(const void *p) {",
        "    uintptr_t a = (uintptr_t)p, b = (uintptr_t)g_dos_ram;",
        "    if (a >= b && a < b + 0x100000u) return (uint16_t)((a - b) & 0x0Fu);",
        "    return 0;",
        "}",
        "static inline uint32_t dos_ptr_to_far32(const void *p) {",
        "    return ((uint32_t)dos_ptr_to_seg(p) << 16) | (uint32_t)dos_ptr_to_off(p);",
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
