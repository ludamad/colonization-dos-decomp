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

typedef struct AutoplayerPolicy {
  int min_pop_before_arm;       /* Min colony pop before arming Free Colonists as Soldiers (2..7) */
  int min_pop_before_expand;    /* Min colony pop before sending Free Colonist to found colony #2+ (2..7) */
  int expand_max_turn;          /* Latest turn to send colonists out to found new colonies (60..300) */
  int min_site_score_second;    /* Minimum site score for founding 2nd+ colony (10..40) */
  int decl_rebel_pct;           /* Target global Rebel Sentiment % before declaring Independence (50..85) */
  int decl_mil_ref_pct;         /* Required military_units as % of ref_reserves_europe (45..110) */
  int decl_min_mil;             /* Floor on military_units for normal Independence declaration (10..24) */
  int decl_min_forts;           /* Minimum completed Forts before normal declaration (1..2) */
  int decl_desperation_year;    /* Year to declare with looser army/fort requirements to beat 1800 (1700..1775) */
  int decl_desperation_mil;     /* Minimum military_units for late-clock declaration (8..20) */
  int artillery_buy_cap;        /* Target military cap for Europe purchases (16..34) */
  int tools_first_art_price;    /* Artillery price threshold above which we buy 100 Tools first (500..1200) */
  int sortie_garrison_thresh;   /* Min Fort garrison before sallying out vs non-adjacent REF (4..10) */
  int pickup_dock_immigrants;   /* Min waiting Europe dock immigrants before idle ship sails to fetch (0=off, 1..3) */
} AutoplayerPolicy;

typedef struct AutoplayerConfig {
  uint32_t seed;         /* Deterministic PRNG seed for fuzzing / tie-breaking */
  int fuzz_pct;          /* 0..100 probability of taking a legal fuzz action */
  int target_colonies;   /* Desired number of colonies to prioritize founding */
  int enable_route_fuzz; /* Allow fuzzing trade-route creation/stepping */
  AutoplayerPolicy policy; /* Tunable long-termism strategic policy parameters */
} AutoplayerConfig;

typedef struct AutoplayerState {
  AutoplayerConfig cfg;
  uint32_t rng_state;

  /* Multi-step modal tracking (matches DOSBox bot safety state machine). */
  int landfall_step;     /* 0 = send Down next, 1 = send Enter next */
  int colony_step;       /* 0 = optimize workers/build ('w'), 1 = close ('esc') */
  int europe_step;       /* 0 = sell, 1 = buy troops, 2 = buy cargo, 3 = sail */
  int consecutive_skips; /* Stuck detector counter */
  int explore_lat_dir;   /* +1 = South, -1 = North sweep when searching for 1492 New World */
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
