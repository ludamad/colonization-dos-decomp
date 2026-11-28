# Module Architecture Map (39 / 39 Decompiled Modules)

Every portable C module preserves its original `VICEROY.EXE` segment / VROOMM
overlay prefix (`seg000_`..`seg007_`, `ovl_01_`..`ovl_31_`) alongside a clear
descriptive name so both human readers and CASM byte-identity tooling map
1-to-1 back to original `VICEROY.EXE`.

## Resident Code Segments (`src/resident/`)

| File | Original Segment | Status | Responsibility |
| --- | --- | --- | --- |
| `seg000_vga_sound_startup.c` | `seg000` | Portable C | Low-level VGA, sound, timer, and engine startup |
| `seg001_map_units_combat.c` | `seg001` | **Linked & Tested** | Turn loop, 4-plane map queries, visibility, doubly-linked unit stacks, combat firepower/defense (`calc_unit_firepower`, `calc_ai_combat_score`), Rebel Sentiment %, colony/nation flag chains |
| `seg002_colony_economy.c` | `seg002` | **Linked & Tested** | Colony economy, field/indoor production, worker assignment, cargo hold packing/transfers, warehouse capacity tiers, construction costs & buildability |
| `seg003_ui_input_sprites.c` | `seg003` | Portable C | Colony state cache (`init_colony_state_full`), viewport/UI/text rendering, PIT timer, mouse/keyboard, RLE sprites |
| `seg004_blit_crt_runtime.c` | `seg004` | Portable C | Sprite blitters, unsigned insertion sort, VGA retrace, Borland C runtime |
| `seg005_audio_xms_vroomm.c` | `seg005` | Portable C | Heap, file I/O, audio/FAB/XMS, and VROOMM runtime helpers |
| `seg006_rtlink_vmm_core.c` | `seg006` | Portable C | `.RTLink/Plus` Virtual Memory Manager (VMM) core |
| `seg007_rtlink_vmm_allocator.c` | `seg007` | Portable C | `.RTLink/Plus` conventional/UMB pool allocator & startup config |

## VROOMM Overlays (`src/overlays/`)

| File | Original Overlay | Status | Responsibility |
| --- | --- | --- | --- |
| `ovl_01_main_loop.c` | `ovl_01` | Portable C | Main map turn loop, keyboard/mouse dispatch, unit orders, tutorials, options |
| `ovl_02_colony_screen.c` | `ovl_02` | Portable C | Colony management UI, worker drag/drop, cargo transfers, build panels |
| `ovl_03_colony_turn_endgame.c` | `ovl_03` | **Linked & Tested** | Colony turn processing (production, food growth → colonist spawn, hammer completion, Liberty Bells → Rebel Sentiment, spoilage, starvation), real colony founding, coastal fort bombardment, **War of Independence Victory & Defeat (`ovl03_process_endgame_state`)** |
| `ovl_04_europe_market.c` | `ovl_04` | **Linked & Tested** | Europe harbor screen, dynamic supply/demand commodity pricing (including Dutch 2/3 price-pressure resistance), royal tax, boycotts, cargo buy/sell, Artillery/Ship purchases, immigrant recruitment |
| `ovl_05_advisors_score.c` | `ovl_05` | Portable C | Advisor reports, Score screen, Hall of Fame |
| `ovl_06_independence_congress.c` | `ovl_06` | Portable C | Founding Fathers, Continental Congress, Declaration of Independence, Royal Expeditionary Force, Foreign Intervention |
| `ovl_07_unit_movement.c` | `ovl_07` | Portable C | Unit movement validation, terrain costs, embarkation, landfall prompts, transport |
| `ovl_08_orders_routes_ocean.c` | `ovl_08` | **Linked & Tested** | Unit orders, pioneering (clear/plow/road), colony founding, automated trade-route execution, transatlantic ocean travel, nation census |
| `ovl_09_status_panel.c` | `ovl_09` | Portable C | Right-hand status panel rendering |
| `ovl_10_menu_bar.c` | `ovl_10` | Portable C | Top menu bar, drop-down groups, menu items & styles |
| `ovl_11_native_missions.c` | `ovl_11` | Portable C | Native missions, village relations, missionary burn events |
| `ovl_12_native_ai_trade.c` | `ovl_12` | Portable C | Native villages, native AI, village trade, skill training, scout visits |
| `ovl_13_european_ai.c` | `ovl_13` | Portable C | European AI strategic planning, unit evaluation, purchase policy |
| `ovl_14_ai_colony_planner.c` | `ovl_14` | Portable C | AI colony turn planning, construction selection, unit dispatch |
| `ovl_15_diplomacy.c` | `ovl_15` | Portable C | Native & European diplomacy, trade visits, nearby contact |
| `ovl_16_combat.c` | `ovl_16` | Portable C | Combat resolution, defender selection, rebel/fort/artillery bonuses, cargo looting, colony raids, promotion, treasure cashing |
| `ovl_17_combat_dialog.c` | `ovl_17` | Portable C | Combat odds comparison dialog |
| `ovl_18_trade_route_editor.c` | `ovl_18` | **Linked & Tested** | Trade route record/stop CRUD, accessibility checks, cargo nibble packing, Lost City Rumors |
| `ovl_19_pathfinding.c` | `ovl_19` | Portable C | Local 16×16 and coarse 15×18 pathfinding & movement scoring |
| `ovl_20_world_mapgen.c` | `ovl_20` | Portable C | World map generation, region graphs, rivers, native placement |
| `ovl_21_map_renderer.c` | `ovl_21` | Portable C | World map & minimap tile rendering |
| `ovl_22_colonizopedia.c` | `ovl_22` | Portable C | Colonizopedia reference & woodcut viewer |
| `ovl_23_dialog_engine.c` | `ovl_23` | Portable C | Modal dialog layout, choices, text inputs |
| `ovl_24_text_resource_parser.c` | `ovl_24` | Portable C | Text/record file parser (`GAME.TXT`, `NAMES.TXT`) |
| `ovl_25_startup_menus.c` | `ovl_25` | Portable C | Startup configuration menus and map I/O |
| `ovl_26_save_load_setup.c` | `ovl_26` | Portable C | Save/load I/O, rules loader, new game setup |
| `ovl_27_resource_arena.c` | `ovl_27` | Portable C | Resource arena allocator & file loader |
| `ovl_28_packed_resources.c` | `ovl_28` | Portable C | Packed/compressed resource codec & loader |
| `ovl_29_diagnostics.c` | `ovl_29` | Portable C | Warning/error diagnostic reporting |
| `ovl_30_palette_debug.c` | `ovl_30` | Portable C | VGA palette fades/calibration, tile debug labels |
| `ovl_31_memory_rects.c` | `ovl_31` | Portable C | Memory management, rectangle preservation, arena cursors |
