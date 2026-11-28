/* Shared Colonization autoplayer & fuzzer policy.
 *
 * Works identically on live DOSBox-X (via pipe mode) and directly on the
 * native C recompilation (via native_engine). Strictly enforces all UI safety
 * invariants (no Escape on map, Enter-only on colony-name prompt, two-step
 * Down -> Enter on landfall prompt, Space rather than Enter to end turn).
 */
#ifndef COLONIZE_AUTOPLAYER_H
#define COLONIZE_AUTOPLAYER_H

#include "col_input.h"

typedef struct AutoplayerConfig {
  uint32_t seed;         /* Deterministic PRNG seed for fuzzing / tie-breaking */
  int fuzz_pct;          /* 0..100 probability of taking a legal fuzz action */
  int target_colonies;   /* Desired number of colonies to prioritize founding */
  int enable_route_fuzz; /* Allow fuzzing trade-route creation/stepping */
} AutoplayerConfig;

typedef struct AutoplayerState {
  AutoplayerConfig cfg;
  uint32_t rng_state;

  /* Multi-step modal tracking (matches DOSBox bot safety state machine). */
  int landfall_step;     /* 0 = send Down next, 1 = send Enter next */
  int colony_step;       /* 0 = optimize workers/build ('w'), 1 = close ('esc') */
  int europe_step;       /* 0 = sell, 1 = buy troops, 2 = buy cargo, 3 = sail */
  int consecutive_skips; /* Stuck detector counter */
  uint32_t steps_decided;
} AutoplayerState;

/* Initializes autoplayer state with defaults (non-zero seed, safe defaults). */
void autoplayer_init(AutoplayerState *ap, const AutoplayerConfig *cfg);

/* Returns default hybrid play+fuzz configuration for a given seed. */
AutoplayerConfig autoplayer_default_config(uint32_t seed, int fuzz_pct);

/* Chooses one normal UI-legal input event given the current observation.
 * Guaranteed NEVER to emit COL_INPUT_ESCAPE on COL_SCREEN_MAP, and NEVER
 * to emit anything other than COL_INPUT_ENTER on COL_SCREEN_COLONY_NAME. */
ColInputEvent autoplayer_decide(AutoplayerState *ap, const ColObservation *obs);

#endif /* COLONIZE_AUTOPLAYER_H */
