/* Implementation of the shared Colonization autoplayer / fuzzer policy and
 * canonical UI-legal input serialization/parsing.
 *
 * Every decision maps to a real keyboard or mouse input that Colonization
 * accepts on both DOS (via DOSBox-X) and the native C recompilation.
 */
#include <stdio.h>
#include <string.h>
#include "autoplayer.h"

/* ============================================================================
 * 1. Deterministic xorshift32 PRNG (identical across x86/arm64/GCC/Clang)
 * ============================================================================ */
static uint32_t ap_rand_u32(AutoplayerState *ap) {
  uint32_t x = ap->rng_state;
  if (x == 0U) x = 0x9E3779B9U;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  ap->rng_state = x;
  return x;
}

static int ap_rand_range(AutoplayerState *ap, int bound) {
  if (bound <= 1) return 0;
  return (int)(ap_rand_u32(ap) % (uint32_t)bound);
}

/* ============================================================================
 * 2. Canonical pipe format & parser (for DOSBox-X bridge and replay tapes)
 * ============================================================================ */
int col_input_format(const ColInputEvent *ev, char *buf, size_t buf_size) {
  if (!ev || !buf || buf_size == 0) return -1;
  switch (ev->kind) {
    case COL_INPUT_MOVE_DIR:
      return snprintf(buf, buf_size, "MOVE %d", (int)ev->dir);
    case COL_INPUT_KEY_CHAR:
      return snprintf(buf, buf_size, "KEY %c", ev->key_char);
    case COL_INPUT_ENTER:
      return snprintf(buf, buf_size, "KEY enter");
    case COL_INPUT_ESCAPE:
      return snprintf(buf, buf_size, "KEY esc");
    case COL_INPUT_SPACE:
      return snprintf(buf, buf_size, "KEY space");
    case COL_INPUT_DOWN:
      return snprintf(buf, buf_size, "KEY down");
    case COL_INPUT_CLICK:
      return snprintf(buf, buf_size, "CLICK %d %d", (int)ev->mouse_x, (int)ev->mouse_y);
    default:
      return snprintf(buf, buf_size, "NONE");
  }
}

int col_input_parse(const char *line, ColInputEvent *out) {
  int a = 0, b = 0;
  char tok[32];

  if (!line || !out) return -1;
  memset(out, 0, sizeof(*out));
  out->reason = "replay";

  if (sscanf(line, "MOVE %d", &a) == 1) {
    if (a < 0 || a > 7) return -2;
    out->kind = COL_INPUT_MOVE_DIR;
    out->dir = (int16_t)a;
    return 0;
  }
  if (sscanf(line, "CLICK %d %d", &a, &b) == 2) {
    out->kind = COL_INPUT_CLICK;
    out->mouse_x = (int16_t)a;
    out->mouse_y = (int16_t)b;
    return 0;
  }
  if (sscanf(line, "KEY %31s", tok) == 1) {
    if (strcmp(tok, "enter") == 0) {
      out->kind = COL_INPUT_ENTER;
      return 0;
    }
    if (strcmp(tok, "esc") == 0) {
      out->kind = COL_INPUT_ESCAPE;
      return 0;
    }
    if (strcmp(tok, "space") == 0) {
      out->kind = COL_INPUT_SPACE;
      return 0;
    }
    if (strcmp(tok, "down") == 0) {
      out->kind = COL_INPUT_DOWN;
      return 0;
    }
    if (tok[0] != '\0' && tok[1] == '\0') {
      out->kind = COL_INPUT_KEY_CHAR;
      out->key_char = tok[0];
      return 0;
    }
  }
  if (strncmp(line, "NONE", 4) == 0) {
    out->kind = COL_INPUT_NONE;
    return 0;
  }
  return -3;
}

int col_obs_parse_line(const char *line, ColObservation *obs) {
  int sc, turn, year, nat, col_cnt, owned_col, u_cnt, r_cnt;
  int au, utype, ux, uy, uord, uholds, ucap, uwater, uincol, uineur;
  int upass, ufound, uplow, uroad, colcargo, sitescore, landfall;
  int dircol, dirsea, distcol;
  int d[8];
  long treasury;
  int n;

  if (!line || !obs) return -1;
  memset(obs, 0, sizeof(*obs));

  n = sscanf(line,
    "OBS %d %d %d %d %ld %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
    &sc, &turn, &year, &nat, &treasury,
    &col_cnt, &owned_col, &u_cnt, &r_cnt,
    &au, &utype, &ux, &uy, &uord, &uholds, &ucap,
    &uwater, &uincol, &uineur, &upass, &ufound, &uplow, &uroad,
    &colcargo, &sitescore, &landfall, &dircol, &dirsea, &distcol,
    &d[0], &d[1], &d[2], &d[3], &d[4], &d[5], &d[6], &d[7]);
  if (n != 37) return -2;

  obs->screen = (ColScreenMode)sc;
  obs->turn = (uint16_t)turn;
  obs->year = (uint16_t)year;
  obs->active_nation = (uint8_t)nat;
  obs->treasury = (int32_t)treasury;
  obs->colony_count = (uint16_t)col_cnt;
  obs->owned_colonies = (uint16_t)owned_col;
  obs->unit_count = (uint16_t)u_cnt;
  obs->route_count = (uint16_t)r_cnt;
  obs->active_unit = (int16_t)au;
  obs->unit_type = (uint8_t)utype;
  obs->unit_x = (uint8_t)ux;
  obs->unit_y = (uint8_t)uy;
  obs->unit_order = (uint8_t)uord;
  obs->unit_holds_occupied = (uint8_t)uholds;
  obs->unit_hold_capacity = (uint8_t)ucap;
  obs->unit_on_water = (uint8_t)uwater;
  obs->unit_in_colony = (uint8_t)uincol;
  obs->unit_in_europe = (uint8_t)uineur;
  obs->unit_has_passengers = (uint8_t)upass;
  obs->unit_can_found = (uint8_t)ufound;
  obs->unit_can_plow = (uint8_t)uplow;
  obs->unit_can_road = (uint8_t)uroad;
  obs->colony_has_cargo = (uint8_t)colcargo;
  obs->current_site_score = (int16_t)sitescore;
  obs->best_landfall_dir = (int8_t)landfall;
  obs->dir_to_nearest_colony = (int8_t)dircol;
  obs->dir_to_high_seas = (int8_t)dirsea;
  obs->dist_to_nearest_colony = (int16_t)distcol;
  {
    int i;
    for (i = 0; i < 8; ++i) obs->dir_move_score[i] = (int16_t)d[i];
  }
  return 0;
}

/* ============================================================================
 * 3. Helper constructors & unit-class predicates
 * ============================================================================ */
static ColInputEvent ev_key(char c, const char *reason) {
  ColInputEvent ev;
  memset(&ev, 0, sizeof(ev));
  ev.kind = COL_INPUT_KEY_CHAR;
  ev.key_char = c;
  ev.reason = reason;
  return ev;
}

static ColInputEvent ev_move(int dir, const char *reason) {
  ColInputEvent ev;
  memset(&ev, 0, sizeof(ev));
  ev.kind = COL_INPUT_MOVE_DIR;
  ev.dir = (int16_t)dir;
  ev.reason = reason;
  return ev;
}

static ColInputEvent ev_simple(ColInputKind kind, const char *reason) {
  ColInputEvent ev;
  memset(&ev, 0, sizeof(ev));
  ev.kind = kind;
  ev.reason = reason;
  return ev;
}

static int is_ship_type(uint8_t t) {
  return (t >= 13U && t <= 18U) ? 1 : 0;
}

static int is_wagon_type(uint8_t t) {
  return (t == 12U) ? 1 : 0;
}

/* Picks the highest-scoring legal move direction (0..7), breaking ties with PRNG. */
static int pick_best_move_dir(AutoplayerState *ap, const ColObservation *obs) {
  int best_dir = -1;
  int16_t best_score = -999;
  int tied[8];
  int n_tied = 0;
  int d;

  for (d = 0; d < 8; ++d) {
    int16_t s = obs->dir_move_score[d];
    if (s <= -900) continue; /* Impassable */
    if (s > best_score) {
      best_score = s;
      n_tied = 0;
      tied[n_tied++] = d;
    } else if (s == best_score) {
      tied[n_tied++] = d;
    }
  }
  if (n_tied > 0) {
    best_dir = tied[ap_rand_range(ap, n_tied)];
  }
  return best_dir;
}

/* Picks a uniformly random legal move direction (0..7) for fuzz exploration. */
static int pick_random_legal_dir(AutoplayerState *ap, const ColObservation *obs) {
  int legal[8];
  int n = 0;
  int d;
  for (d = 0; d < 8; ++d) {
    if (obs->dir_move_score[d] > -900) {
      legal[n++] = d;
    }
  }
  if (n == 0) return -1;
  return legal[ap_rand_range(ap, n)];
}

/* ============================================================================
 * 4. Public Autoplayer API
 * ============================================================================ */
AutoplayerConfig autoplayer_default_config(uint32_t seed, int fuzz_pct) {
  AutoplayerConfig cfg;
  cfg.seed = (seed == 0U) ? 0xC0101492U : seed;
  cfg.fuzz_pct = fuzz_pct;
  cfg.target_colonies = 4;
  cfg.enable_route_fuzz = 1;
  return cfg;
}

void autoplayer_init(AutoplayerState *ap, const AutoplayerConfig *cfg) {
  memset(ap, 0, sizeof(*ap));
  if (cfg) {
    ap->cfg = *cfg;
  } else {
    ap->cfg = autoplayer_default_config(0xC0101492U, 25);
  }
  ap->rng_state = (ap->cfg.seed == 0U) ? 0xC0101492U : ap->cfg.seed;
}

ColInputEvent autoplayer_decide(AutoplayerState *ap, const ColObservation *obs) {
  int do_fuzz;
  ++ap->steps_decided;

  /* ---- SAFETY RULE 1: Colony naming dialog accepts ONLY Enter! ---- */
  if (obs->screen == COL_SCREEN_COLONY_NAME) {
    ap->landfall_step = 0;
    return ev_simple(COL_INPUT_ENTER, "accept_colony_name");
  }

  /* ---- SAFETY RULE 2: Landfall prompt needs Down then Enter (2 steps)! ---- */
  if (obs->screen == COL_SCREEN_LANDFALL_PROMPT) {
    if (ap->landfall_step == 0) {
      ap->landfall_step = 1;
      return ev_simple(COL_INPUT_DOWN, "landfall_select_disembark");
    }
    ap->landfall_step = 0;
    return ev_simple(COL_INPUT_ENTER, "landfall_confirm");
  }
  ap->landfall_step = 0;

  /* ---- SAFETY RULE 3: Close colony view safely with Escape ---- */
  if (obs->screen == COL_SCREEN_COLONY_VIEW) {
    return ev_simple(COL_INPUT_ESCAPE, "close_colony_view");
  }

  /* ---- SAFETY RULE 4: Dismiss generic dialogs with Enter ---- */
  if (obs->screen == COL_SCREEN_DIALOG) {
    return ev_simple(COL_INPUT_ENTER, "dismiss_dialog");
  }

  /* ---- Europe Harbor screen: unload/sell, buy/load, then sail home ---- */
  if (obs->screen == COL_SCREEN_EUROPE) {
    if (obs->unit_holds_occupied > 0 && ap->europe_step == 0) {
      ap->europe_step = 1;
      return ev_key('u', "europe_sell_cargo");
    }
    if (obs->treasury >= 250 && obs->unit_holds_occupied < obs->unit_hold_capacity &&
        ap->europe_step <= 1) {
      ap->europe_step = 2;
      return ev_key('l', "europe_buy_cargo");
    }
    ap->europe_step = 0;
    return ev_key('e', "europe_set_sail");
  }
  ap->europe_step = 0;

  /* ---- Main Map Screen (NEVER emit COL_INPUT_ESCAPE here!) ---- */
  if (obs->active_unit < 0) {
    ++ap->consecutive_skips;
    return ev_simple(COL_INPUT_SPACE, "end_turn_no_unit");
  }
  ap->consecutive_skips = 0;

  /* Decide whether this step uses fuzz exploration vs goal-directed play. */
  do_fuzz = (ap->cfg.fuzz_pct > 0 && ap_rand_range(ap, 100) < ap->cfg.fuzz_pct);

  if (do_fuzz) {
    /* Fuzz bucket: exercise legal edge-case commands without breaking UI safety */
    int pick = ap_rand_range(ap, 10);
    if (pick <= 3) {
      int rdir = pick_random_legal_dir(ap, obs);
      if (rdir >= 0) return ev_move(rdir, "fuzz_move");
    } else if (pick == 4 && obs->unit_can_found && obs->owned_colonies < 12) {
      return ev_key('b', "fuzz_found_colony");
    } else if (pick == 5 && obs->unit_can_plow) {
      return ev_key('p', "fuzz_plow");
    } else if (pick == 6 && obs->unit_can_road) {
      return ev_key('r', "fuzz_road");
    } else if (pick == 7 && obs->unit_in_colony && obs->unit_hold_capacity > 0) {
      if (obs->unit_holds_occupied > 0) return ev_key('u', "fuzz_unload");
      if (obs->colony_has_cargo) return ev_key('l', "fuzz_load");
    } else if (pick == 8 && ap->cfg.enable_route_fuzz &&
               obs->unit_hold_capacity > 0 && obs->owned_colonies >= 2) {
      return ev_key('t', "fuzz_trade_route");
    } else if (pick == 9) {
      return ev_simple(COL_INPUT_SPACE, "fuzz_skip");
    }
  }

  /* ---- Smart Goal-Directed Policy ---- */

  /* 1. Active trade-route unit: step its automated route directly */
  if (obs->unit_order == 2) {
    return ev_key('t', "step_active_trade_route");
  }

  /* 2. Ship logic: land passengers, shuttle cargo, sail to Europe, or start route */
  if (is_ship_type(obs->unit_type)) {
    if (obs->unit_in_europe) {
      if (obs->unit_holds_occupied > 0) return ev_key('u', "ship_europe_sell");
      return ev_key('e', "ship_europe_depart");
    }
    /* If carrying passengers and adjacent to good land, make landfall! */
    if (obs->unit_has_passengers && obs->best_landfall_dir >= 0) {
      return ev_move((int)obs->best_landfall_dir, "ship_make_landfall");
    }
    /* If docked at own colony: load cargo or kick off a trade route */
    if (obs->unit_in_colony) {
      if (obs->unit_holds_occupied < obs->unit_hold_capacity && obs->colony_has_cargo) {
        return ev_key('l', "ship_load_colony_cargo");
      }
      if (obs->unit_holds_occupied > 0 && obs->dir_to_high_seas >= 0) {
        return ev_move((int)obs->dir_to_high_seas, "ship_sail_to_europe");
      }
      if (ap->cfg.enable_route_fuzz && obs->owned_colonies >= 2) {
        return ev_key('t', "ship_start_trade_route");
      }
    }
    /* Carrying cargo on open water -> head for high seas to sell in Europe! */
    if (obs->unit_holds_occupied > 0 && obs->dir_to_high_seas >= 0) {
      return ev_move((int)obs->dir_to_high_seas, "ship_head_high_seas");
    }
    /* Empty ship -> explore or sail toward own coastal colony */
    {
      int d = pick_best_move_dir(ap, obs);
      if (d >= 0) return ev_move(d, "ship_explore");
    }
    return ev_simple(COL_INPUT_SPACE, "ship_wait");
  }

  /* 3. Wagon Train logic: establish land trade routes or load/unload at colonies */
  if (is_wagon_type(obs->unit_type)) {
    if (ap->cfg.enable_route_fuzz && obs->owned_colonies >= 2) {
      return ev_key('t', "wagon_start_trade_route");
    }
    if (obs->unit_in_colony) {
      if (obs->unit_holds_occupied > 0) return ev_key('u', "wagon_unload");
      if (obs->colony_has_cargo) return ev_key('l', "wagon_load");
    }
    if (obs->dir_to_nearest_colony >= 0 && obs->dist_to_nearest_colony > 0) {
      return ev_move((int)obs->dir_to_nearest_colony, "wagon_to_colony");
    }
    {
      int d = pick_best_move_dir(ap, obs);
      if (d >= 0) return ev_move(d, "wagon_roam");
    }
    return ev_simple(COL_INPUT_SPACE, "wagon_wait");
  }

  /* 4. Eligible colonist: found a colony on a good site (or immediately if we have none) */
  if (obs->unit_can_found) {
    int want_colony = (obs->owned_colonies == 0) ||
                      ((int)obs->owned_colonies < ap->cfg.target_colonies &&
                       obs->current_site_score >= 25 &&
                       obs->dist_to_nearest_colony >= 3);
    if (want_colony) {
      return ev_key('b', "found_colony");
    }
  }

  /* 5. Pioneer: improve tiles near colonies (road first, then clear/plow) */
  if (obs->unit_can_road && obs->dist_to_nearest_colony <= 2) {
    return ev_key('r', "pioneer_build_road");
  }
  if (obs->unit_can_plow && obs->dist_to_nearest_colony <= 2) {
    return ev_key('p', "pioneer_clear_or_plow");
  }

  /* 6. Otherwise explore toward the highest-scoring adjacent tile */
  {
    int d = pick_best_move_dir(ap, obs);
    if (d >= 0) return ev_move(d, "unit_explore");
  }
  return ev_simple(COL_INPUT_SPACE, "unit_skip");
}
