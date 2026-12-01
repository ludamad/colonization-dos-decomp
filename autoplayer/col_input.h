/* Shared UI-legal input protocol and observation snapshot for the Colonization
 * autoplayer / fuzzer.
 *
 * Both backends speak this exact interface:
 *   1. Native C recompilation backend (autoplayer/native_engine.c): feeds
 *      ColInputEvent directly into the emulated keyboard/mouse input dispatcher
 *      driving real decompiled seg001.c + ovl_08.c + ovl_18.c routines.
 *   2. Live DOSBox-X pipe backend (scripts/dosbox-autoplayer.sh): serializes
 *      ColObservation lines over stdin to `autoplayer --mode=pipe` and injects
 *      the returned UI-legal commands (KEY / MOVE / CLICK) into DOSBox-X.
 */
#ifndef COLONIZE_COL_INPUT_H
#define COLONIZE_COL_INPUT_H

#include <stdint.h>
#include <stddef.h>

/* Active UI screen modes matching original Colonization & DOSBox bot rules. */
typedef enum ColScreenMode {
  COL_SCREEN_MAP             = 0, /* Main world map; NEVER send Escape here! */
  COL_SCREEN_LANDFALL_PROMPT = 1, /* "Make Landfall?" -> Down, then Enter */
  COL_SCREEN_COLONY_NAME     = 2, /* Colony naming text box -> ONLY Enter! */
  COL_SCREEN_COLONY_VIEW     = 3, /* Colony management (DS:0x0890=1) -> Esc safe */
  COL_SCREEN_EUROPE          = 4, /* European harbor screen */
  COL_SCREEN_DIALOG          = 5  /* Generic info/notification modal -> Enter */
} ColScreenMode;

/* Normal UI-legal input events accepted by both DOSBox-X and native C. */
typedef enum ColInputKind {
  COL_INPUT_NONE     = 0,
  COL_INPUT_MOVE_DIR = 1, /* dir 0..7: N, NE, E, SE, S, SW, W, NW */
  COL_INPUT_KEY_CHAR = 2, /* ASCII letter: 'b','p','r','l','u','t','f','s','e' */
  COL_INPUT_ENTER    = 3, /* Confirm dialog / accept colony name */
  COL_INPUT_ESCAPE   = 4, /* Close colony/Europe screen (NEVER on MAP!) */
  COL_INPUT_SPACE    = 5, /* Skip unit / end turn safely */
  COL_INPUT_DOWN     = 6, /* Menu cursor down (used for Landfall prompt) */
  COL_INPUT_CLICK    = 7  /* Staged mouse click (x, y in 320x200 VGA coords) */
} ColInputKind;

typedef struct ColInputEvent {
  ColInputKind kind;
  int16_t dir;       /* 0..7 for COL_INPUT_MOVE_DIR */
  char key_char;     /* ASCII lowercase key for COL_INPUT_KEY_CHAR */
  int16_t mouse_x;   /* 0..319 for COL_INPUT_CLICK */
  int16_t mouse_y;   /* 0..199 for COL_INPUT_CLICK */
  const char *reason;/* Short human-readable tag for logs / replay tapes */
} ColInputEvent;

/* Compact read-only observation snapshot fed to the autoplayer policy.
 * Populated either from live C game globals or parsed from a DOSBox pipe line. */
typedef struct ColObservation {
  ColScreenMode screen;
  uint16_t turn;
  uint16_t year;
  uint8_t active_nation;
  int32_t treasury;

  uint16_t colony_count;
  uint16_t owned_colonies;
  uint16_t unit_count;
  uint16_t route_count;

  /* Currently selected active unit (active_unit < 0 if none awaiting input). */
  int16_t active_unit;
  uint8_t unit_type;
  uint8_t unit_x;
  uint8_t unit_y;
  uint8_t unit_order;
  uint8_t unit_holds_occupied;
  uint8_t unit_hold_capacity;
  uint8_t unit_on_water;
  uint8_t unit_in_colony;
  uint8_t unit_in_europe;
  uint8_t unit_has_passengers;
  uint8_t unit_can_found;      /* Eligible colonist on valid unowned land tile */
  uint8_t unit_can_plow;       /* Pioneer on unimproved/forested land tile */
  uint8_t unit_can_road;       /* Pioneer on roadless land tile */
  uint8_t colony_has_cargo;    /* Current colony has >= 1 loadable commodity */

  /* Pre-scored local navigation hints around the active unit (8 directions).
   * -1000 means impassable / out-of-bounds for this unit class. */
  int16_t dir_move_score[8];
  int16_t current_site_score;  /* Colony site quality of unit's current tile */
  int8_t best_landfall_dir;    /* 0..7 if ship can disembark onto land, else -1 */
  int8_t dir_to_nearest_colony;/* 0..7 toward nearest owned colony, else -1 */
  int8_t dir_to_high_seas;     /* 0..7 toward nearest high-seas tile, else -1 */
  int16_t dist_to_nearest_colony;

  /* Full-game strategic telemetry (Rebel Sentiment, Economy, War of Independence) */
  uint8_t global_rebel_pct;        /* 0..100 pop-weighted Sons of Liberty % */
  uint8_t independence_declared;   /* 1 once War of Independence has begun */
  uint8_t independence_won;        /* 1 once real ovl_03 sets VICTORY bit 0x08 */
  uint8_t game_lost;               /* 1 if real ovl_03 ended game in defeat */
  uint16_t military_units;         /* Owned Soldiers + Dragoons + Artillery */
  uint16_t fortified_colonies;     /* Owned colonies with Stockade/Fort/Fortress */
  uint16_t ref_units_on_map;       /* Royal Expeditionary Force units on land */
  uint16_t ref_reserves_europe;    /* Royal Expeditionary Force units left in Europe */
  uint8_t unit_is_combat;          /* 1 if active unit can attack/defend */
  uint8_t colony_needs_manage;     /* 1 if current colony needs build/worker tuning */
  uint8_t colony_can_arm;          /* 1 if colonist can equip muskets/horses here */
  uint8_t colony_needs_worker;     /* 1 if colony has room to absorb Free Colonist */
  uint8_t colony_under_threat;     /* 1 if REF unit is within 3 tiles of an owned colony */
  uint8_t colony_garrison_count;   /* Friendly combat units stationed on current colony tile */
  uint16_t artillery_price;        /* Current Europe Artillery price (500 + 100 * purchased) */
  uint8_t unit_has_import_cargo;   /* 1 if ship carries Tools/Muskets/Horses to deliver to colony */
  uint8_t unit_has_export_cargo;   /* 1 if ship carries cash exports (Sugar/Furs/Rum/Coats/etc.) */
  uint8_t unit_free_slots;         /* Remaining free cargo/passenger slots on active transport */
  uint8_t owned_ships;             /* Total owned ships (on map, in transit, or in Europe) */
  uint8_t empire_needs_war_supplies;/* 1 if any colony needs Tools (<80) or Muskets (<100) & no ship bringing them */
  int8_t dir_to_nearest_ref;       /* 0..7 toward nearest REF enemy, else -1 */
  int16_t dist_to_nearest_ref;     /* Distance to nearest REF enemy (999 if none) */
  int8_t dir_attack_ref;           /* 0..7 to attack adjacent REF enemy, else -1 */
  int8_t dir_to_threatened_colony; /* 0..7 toward nearest threatened colony, else -1 */
  uint8_t colony_pop;              /* Population of current colony when unit_in_colony == 1 */
  uint8_t europe_dock_waiting;     /* Count of free Crosses immigrants waiting on Europe dock */
  int8_t dir_to_nearest_land;      /* 0..7 toward nearest unowned land tile (for 1492 landfall) */
  uint16_t military_power;         /* Combat-weighted army strength (Artillery=3, Cav/Dragoon=2, Soldier=1) */
} ColObservation;

/* Formats a ColInputEvent into the canonical single-line pipe command
 * (e.g. "KEY b", "MOVE 2", "KEY enter", "KEY down", "KEY space", "CLICK 160 100"). */
int col_input_format(const ColInputEvent *ev, char *buf, size_t buf_size);

/* Parses a canonical single-line pipe command back into a ColInputEvent.
 * Returns 0 on success, non-zero on malformed input. */
int col_input_parse(const char *line, ColInputEvent *out);

/* Parses a single-line observation sent by the DOSBox-X pipe bridge:
 *   OBS screen turn year nation treasury col_cnt owned_col unit_cnt routes \
 *       au utype ux uy uord uholds ucap uwater uincol uineur upass ufound \
 *       uplow uroad colcargo sitescore landfall dircol dirsea distcol \
 *       d0 d1 d2 d3 d4 d5 d6 d7
 * Returns 0 on success, non-zero on parse failure. */
int col_obs_parse_line(const char *line, ColObservation *obs);

#endif /* COLONIZE_COL_INPUT_H */
