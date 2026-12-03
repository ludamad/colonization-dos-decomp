# Sid Meier's Colonization (1994 DOS) — Portable C Decompilation & Test Suite
CC ?= cc
PYTHON ?= python3

IS_CLANG := $(shell $(CC) --version 2>&1 | grep -qi clang && echo 1 || echo 0)
ifeq ($(IS_CLANG),1)
  COMP_WARN_FLAGS := -Wno-incompatible-library-redeclaration
else
  COMP_WARN_FLAGS := -Wno-builtin-declaration-mismatch -Wno-implicit-function-declaration
endif

COMMON_CFLAGS := -std=c99 -O1 -g -fno-common -Wall -Wextra \
  -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable \
  -Wno-unused-but-set-variable -Wno-unused-label -Wno-sign-compare \
  $(COMP_WARN_FLAGS) \
  -Isrc/overlays -Itests -Iautoplayer

SANITIZE_FLAGS ?= -fsanitize=address,undefined -fno-omit-frame-pointer
TEST_PROFILE ?= san
EXTRA_CFLAGS ?=
TEST_CFLAGS := $(COMMON_CFLAGS) $(SANITIZE_FLAGS) $(EXTRA_CFLAGS)
OBJ_CFLAGS := -std=c99 -O2 -Isrc/overlays $(COMP_WARN_FLAGS) $(EXTRA_CFLAGS)

ALL_C_MODULES := $(sort $(wildcard src/overlays/ovl_*.c) $(wildcard src/resident/seg*.c))
ALL_OBJS := $(patsubst src/%.c,out/obj/%.o,$(ALL_C_MODULES))

CORE_GAME_SRCS := \
  tests/trade_route_harness.c \
  tests/ovl04_runtime_shim.c \
  tests/ovl_full_bridge.c \
  tests/ovl_ai_bridge.c \
  tests/ovl_single_source_bridge.c \
  tests/dos_snapshot.c \
  src/resident/seg001_map_units_combat.c \
  src/resident/seg002_colony_economy.c \
  src/overlays/ovl_03_colony_turn_endgame.c \
  src/overlays/ovl_04_europe_market.c \
  src/overlays/ovl_06_independence_congress.c \
  src/overlays/ovl_07_unit_movement.c \
  src/overlays/ovl_08_orders_routes_ocean.c \
  src/overlays/ovl_11_native_missions.c \
  src/overlays/ovl_12_native_ai_trade.c \
  src/overlays/ovl_13_european_ai.c \
  src/overlays/ovl_14_ai_colony_planner.c \
  src/overlays/ovl_15_diplomacy.c \
  src/overlays/ovl_16_combat.c \
  src/overlays/ovl_18_trade_route_editor.c \
  src/overlays/ovl_19_pathfinding.c \
  src/overlays/ovl_20_world_mapgen.c

AUTOPLAYER_EXTRA_SRCS := \
  autoplayer/autoplayer.c \
  autoplayer/native_engine.c

AUTOPLAYER_SRCS := $(AUTOPLAYER_EXTRA_SRCS) $(CORE_GAME_SRCS)

CORE_GAME_OBJS := $(patsubst %.c,out/test_obj/$(TEST_PROFILE)/%.o,$(CORE_GAME_SRCS))
AUTOPLAYER_OBJS := $(patsubst %.c,out/test_obj/$(TEST_PROFILE)/%.o,$(AUTOPLAYER_SRCS))

.PHONY: all compile-all autoplayer test test-release check-portable casm-test clean

all: check-portable compile-all autoplayer test casm-test

out/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(OBJ_CFLAGS) -c $< -o $@

out/test_obj/$(TEST_PROFILE)/%.o: %.c tests/trade_route_harness.h
	@mkdir -p $(dir $@)
	@$(CC) $(TEST_CFLAGS) -c $< -o $@

# Compile all 39 decompiled modules (31 VROOMM overlays + 8 resident segments)
compile-all: $(ALL_OBJS)
	@echo "Compiled $(words $(ALL_OBJS))/39 decompiled C modules with $(CC)!"

# Static portability audit (zero raw ptr casts, zero XML/CASM-GAP leftovers, clang compile check)
check-portable:
	@$(PYTHON) tools/check_portable_overlays.py $(ALL_C_MODULES)

# SDL2 flags used by out/colonize_native39 (real 1994 37-module engine)
SDL_CFLAGS ?= $(shell sdl2-config --cflags 2>/dev/null || pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   ?= $(shell sdl2-config --libs 2>/dev/null || pkg-config --libs sdl2 2>/dev/null)

# Build dual-mode autoplayer/fuzzer CLI (native C engine + DOSBox-X pipe mode)
autoplayer: $(AUTOPLAYER_OBJS)
	@mkdir -p out
	@$(CC) $(TEST_CFLAGS) \
	  autoplayer/main.c \
	  $(AUTOPLAYER_OBJS) \
	  -o out/autoplayer
	@echo "Built out/autoplayer (supports --mode=native and --mode=pipe)"

# Build and run all native game-logic, trade-route, and autoplayer fuzz suites
test: $(AUTOPLAYER_OBJS)
	@mkdir -p out/tests
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_memdump_smoke.c \
	  out/test_obj/$(TEST_PROFILE)/tests/dos_snapshot.o \
	  -o out/tests/test_memdump_smoke
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_seg001_game_logic.c \
	  out/test_obj/$(TEST_PROFILE)/tests/dos_snapshot.o \
	  tests/seg001_runtime_shim.c \
	  out/test_obj/$(TEST_PROFILE)/src/resident/seg001_map_units_combat.o \
	  -o out/tests/test_seg001_game_logic
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_trade_routes.c \
	  $(CORE_GAME_OBJS) \
	  -o out/tests/test_trade_routes
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_seg002_colony_economy.c \
	  $(CORE_GAME_OBJS) \
	  -o out/tests/test_seg002_colony_economy
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_ovl03_colony_turn.c \
	  $(CORE_GAME_OBJS) \
	  -o out/tests/test_ovl03_colony_turn
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_ovl04_europe_market.c \
	  $(CORE_GAME_OBJS) \
	  -o out/tests/test_ovl04_europe_market
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_combat_and_independence.c \
	  $(AUTOPLAYER_OBJS) \
	  -o out/tests/test_combat_and_independence
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_ai_and_mapgen.c \
	  $(CORE_GAME_OBJS) \
	  -o out/tests/test_ai_and_mapgen
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_autoplayer_fuzz.c \
	  $(AUTOPLAYER_OBJS) \
	  -o out/tests/test_autoplayer_fuzz
	@$(CC) $(TEST_CFLAGS) \
	  tests/test_full_game_win.c \
	  $(AUTOPLAYER_OBJS) \
	  -o out/tests/test_full_game_win
	@./out/tests/test_memdump_smoke
	@./out/tests/test_seg001_game_logic
	@./out/tests/test_seg002_colony_economy
	@./out/tests/test_ovl03_colony_turn
	@./out/tests/test_ovl04_europe_market
	@./out/tests/test_combat_and_independence
	@./out/tests/test_ai_and_mapgen
	@./out/tests/test_trade_routes
	@./out/tests/test_autoplayer_fuzz
	@./out/tests/test_full_game_win
	@echo "ALL NATIVE TESTS PASSED!"

# Also verify -O2 optimized build (without sanitizers)
test-release:
	@$(MAKE) test TEST_PROFILE=rel SANITIZE_FLAGS="-O2"

# Verify toggleable bugfix patch suite (-DCOL_PATCH_ALL) under ASan + UBSan
test-patched:
	@$(MAKE) test TEST_PROFILE=patched EXTRA_CFLAGS="-DCOL_PATCH_ALL"

# Run standalone CASM x86-16 compiler test suite (Node >= 22.6 + NASM)
casm-test:
	@bash tools/casm/tests/run.sh

clean:
	@rm -rf out

# Unsanitized FFI library and debugger-friendly native differential executable.
DIFF_BRIDGE := tools/diff_check/viceroy_diff_bridge.c
DIFF_EXT := $(if $(filter Darwin,$(shell uname -s)),dylib,so)
.PHONY: diff-lib diff-step
diff-lib: out/libviceroy_diff.$(DIFF_EXT)
diff-step: out/diff_step
out/libviceroy_diff.$(DIFF_EXT): $(CORE_GAME_SRCS) $(DIFF_BRIDGE) tools/diff_check/viceroy_diff_bridge.h tests/trade_route_harness.h
	@mkdir -p out
	$(CC) $(COMMON_CFLAGS) -fPIC -shared $(CORE_GAME_SRCS) $(DIFF_BRIDGE) -o $@
out/diff_step: $(CORE_GAME_SRCS) $(DIFF_BRIDGE) tools/diff_check/diff_step_main.c tools/diff_check/viceroy_diff_bridge.h tests/trade_route_harness.h
	@mkdir -p out
	$(CC) $(COMMON_CFLAGS) -O0 $(CORE_GAME_SRCS) $(DIFF_BRIDGE) tools/diff_check/diff_step_main.c -o $@

# Full 37-module native executable (seg000..seg005 + ovl_01..ovl_31) linked
# onto 1 MiB virtual DOS RAM + SDL2 DOS Hardware HAL.
NATIVE39_CFLAGS ?= $(if $(EXTRA_CFLAGS),$(EXTRA_CFLAGS),-DCOL_PATCH_ALL)

.PHONY: native39
native39: out/colonize_native39
out/colonize_native39: tools/gen_native39.py src/platform/dos_hal/dos_hal.h src/platform/dos_hal/dos_native39_ai.h src/platform/dos_hal/dos_hal_core.c src/platform/dos_hal/dos_native39_main.c src/platform/dos_hal/dos_native39_autoplay.c src/platform/dos_hal/dos_native39_mcts.c src/platform/dos_sdl/dos_sdl_hw.c src/platform/dos_sdl/dos_sdl_assets.c src/platform/dos_sdl/dos_sdl_audio.c
	EXTRA_CFLAGS="$(NATIVE39_CFLAGS)" python3 tools/gen_native39.py --compile
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/overlays -c out/native39/gen_ds_layout.S -o out/native39/gen_ds_layout.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/overlays -c out/native39/gen_thunk_dispatch.S -o out/native39/gen_thunk_dispatch.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/overlays -c out/native39/gen_thunk_adapters.c -o out/native39/gen_thunk_adapters.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/overlays -c out/native39/gen_host_globals.c -o out/native39/gen_host_globals.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/overlays -c out/native39/gen_unmapped_stubs.c -o out/native39/gen_unmapped_stubs.o
	$(CC) -std=c99 -O1 -g -fno-common -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -include out/native39/viceroy_types_packed.h -Isrc/overlays -Isrc/defs -Isrc/platform/dos_sdl -Isrc/platform/dos_hal $(SDL_CFLAGS) $(NATIVE39_CFLAGS) -c src/platform/dos_hal/dos_hal_core.c -o out/native39/dos_hal_core.o
	$(CC) -std=c99 -O1 -g -fno-common -Wall -Wextra -Wno-unused-parameter -Isrc/overlays -Isrc/defs -Isrc/platform/dos_sdl -Isrc/platform/dos_hal $(SDL_CFLAGS) $(NATIVE39_CFLAGS) -c src/platform/dos_hal/dos_native39_main.c -o out/native39/dos_native39_main.o
	$(CC) -std=c99 -O1 -g -fno-common -Wall -Wextra -Wno-unused-parameter -Isrc/overlays -Isrc/defs -Isrc/platform/dos_sdl -Isrc/platform/dos_hal $(SDL_CFLAGS) $(NATIVE39_CFLAGS) -c src/platform/dos_hal/dos_native39_autoplay.c -o out/native39/dos_native39_autoplay.o
	$(CC) -std=c99 -O1 -g -fno-common -Wall -Wextra -Wno-unused-parameter -Isrc/overlays -Isrc/defs -Isrc/platform/dos_sdl -Isrc/platform/dos_hal $(SDL_CFLAGS) $(NATIVE39_CFLAGS) -c src/platform/dos_hal/dos_native39_mcts.c -o out/native39/dos_native39_mcts.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/platform/dos_sdl $(SDL_CFLAGS) -c src/platform/dos_sdl/dos_sdl_hw.c -o out/native39/dos_sdl_hw.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/platform/dos_sdl $(SDL_CFLAGS) -c src/platform/dos_sdl/dos_sdl_assets.c -o out/native39/dos_sdl_assets.o
	$(CC) -std=c99 -O1 -g -fno-common -Isrc/platform/dos_sdl $(SDL_CFLAGS) -c src/platform/dos_sdl/dos_sdl_audio.c -o out/native39/dos_sdl_audio.o
	$(CC) -g out/native39/obj/*.o out/native39/gen_ds_layout.o out/native39/gen_thunk_dispatch.o out/native39/gen_thunk_adapters.o out/native39/gen_host_globals.o out/native39/gen_unmapped_stubs.o out/native39/dos_hal_core.o out/native39/dos_native39_main.o out/native39/dos_native39_autoplay.o out/native39/dos_native39_mcts.o out/native39/dos_sdl_hw.o out/native39/dos_sdl_assets.o out/native39/dos_sdl_audio.o $(SDL_LIBS) -lm -o $@
