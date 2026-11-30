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
  int greb = 0, idecl = 0, iwon = 0, glost = 0, mil = 0, fcol = 0;
  int refmap = 0, refres = 0, ucomb = 0, dref = -1, distref = 999, datk = -1;
  long treasury;
  int n;

  if (!line || !obs) return -1;
  memset(obs, 0, sizeof(*obs));
  obs->dir_to_nearest_ref = -1;
  obs->dist_to_nearest_ref = 999;
  obs->dir_attack_ref = -1;
  obs->dir_to_threatened_colony = -1;

  n = sscanf(line,
    "OBS %d %d %d %d %ld %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
    &sc, &turn, &year, &nat, &treasury,
    &col_cnt, &owned_col, &u_cnt, &r_cnt,
    &au, &utype, &ux, &uy, &uord, &uholds, &ucap,
    &uwater, &uincol, &uineur, &upass, &ufound, &uplow, &uroad,
    &colcargo, &sitescore, &landfall, &dircol, &dirsea, &distcol,
    &d[0], &d[1], &d[2], &d[3], &d[4], &d[5], &d[6], &d[7],
    &greb, &idecl, &iwon, &glost, &mil, &fcol,
    &refmap, &refres, &ucomb, &dref, &distref, &datk);
  if (n < 37) return -2;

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
  if (n >= 49) {
    obs->global_rebel_pct = (uint8_t)greb;
    obs->independence_declared = (uint8_t)idecl;
    obs->independence_won = (uint8_t)iwon;
    obs->game_lost = (uint8_t)glost;
    obs->military_units = (uint16_t)mil;
    obs->fortified_colonies = (uint16_t)fcol;
    obs->ref_units_on_map = (uint16_t)refmap;
    obs->ref_reserves_europe = (uint16_t)refres;
    obs->unit_is_combat = (uint8_t)ucomb;
    obs->dir_to_nearest_ref = (int8_t)dref;
    obs->dist_to_nearest_ref = (int16_t)distref;
    obs->dir_attack_ref = (int8_t)datk;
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

  /* ---- SAFETY RULE 3: Colony View -> optimize workers/build, then Escape ---- */
  if (obs->screen == COL_SCREEN_COLONY_VIEW) {
    if (ap->colony_step == 0) {
      ap->colony_step = 1;
      return ev_key('w', "colony_optimize_workers_and_build");
    }
    ap->colony_step = 0;
    return ev_simple(COL_INPUT_ESCAPE, "close_colony_view");
  }
  ap->colony_step = 0;

  /* ---- SAFETY RULE 4: Dismiss generic dialogs with Enter ---- */
  if (obs->screen == COL_SCREEN_DIALOG) {
    return ev_simple(COL_INPUT_ENTER, "dismiss_dialog");
  }

  /* ---- Europe Harbor screen: sell cargo, buy Artillery/Veterans/Tools, sail ---- */
  if (obs->screen == COL_SCREEN_EUROPE) {
    if (obs->unit_holds_occupied > 0 && ap->europe_step == 0) {
      ap->europe_step = 1;
      return ev_key('u', "europe_sell_cargo");
    }
    if (obs->treasury >= 600 && obs->military_units < 32 && ap->europe_step <= 1) {
      ap->europe_step = 2;
      return ev_key('k', "europe_buy_artillery_or_veteran");
    }
    if (obs->treasury >= 250 && obs->unit_holds_occupied < obs->unit_hold_capacity &&
        ap->europe_step <= 2) {
      ap->europe_step = 3;
      return ev_key('l', "europe_buy_cargo");
    }
    ap->europe_step = 0;
    return ev_key('e', "europe_set_sail");
  }
  ap->europe_step = 0;

  /* ---- Main Map Screen (NEVER emit COL_INPUT_ESCAPE here!) ---- */
  if (obs->independence_won || obs->game_lost) {
    return ev_simple(COL_INPUT_SPACE, "game_finished");
  }
  if (obs->active_unit < 0) {
    ++ap->consecutive_skips;
    return ev_simple(COL_INPUT_SPACE, "end_turn_no_unit");
  }
  ap->consecutive_skips = 0;

  /* Decide whether this step uses fuzz exploration vs goal-directed grand strategy. */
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

  /* ==========================================================================
   * 4-PHASE REALISTIC GRAND-STRATEGY POLICY (100% UI-legal, zero cheats)
   *   Phase I   (Expand):       Landfall, found colonies, clear/plow/road
   *   Phase II  (Industrialize): Tune colony workers/builds, ship exports to
   *                              Europe, buy Artillery/Veterans/Tools/Muskets
   *   Phase III (Revolution):   Drive Sons of Liberty >= 50% with Statesmen,
   *                              fortify Stockade/Fort garrisons
   *   Phase IV  (Independence): Declare Independence ('i'), crush REF waves!
   * ========================================================================== */

  /* Phase IV Trigger: Declare Independence once rebel sentiment is high and Forts are garrisoned:
   *   - 2+ Forts + >= 70% rebels + >= 24 military units
   *   - OR 2+ Forts + >= 55% rebels + >= 26 military units
   *   - OR >= 1650 with 1+ Fort, >= 55% rebels, and >= 22 units */
  if (!obs->independence_declared && obs->global_rebel_pct >= 50U &&
      obs->fortified_colonies >= 1U &&
      ((obs->fortified_colonies >= 2U && obs->global_rebel_pct >= 70U && obs->military_units >= 24U) ||
       (obs->fortified_colonies >= 2U && obs->global_rebel_pct >= 55U && obs->military_units >= 26U) ||
       (obs->year >= 1665U && obs->global_rebel_pct >= 60U && obs->military_units >= 26U) ||
       (obs->year >= 1700U && obs->fortified_colonies >= 2U && obs->global_rebel_pct >= 60U && obs->military_units >= 22U))) {
    return ev_key('i', "declare_independence");
  }

  /* If all our ships were sunk by enemy warships/privateers, open Europe Advisor ('e')
   * to purchase a replacement Caravel/Merchantman! */
  if (!obs->independence_declared && obs->owned_ships == 0U && obs->treasury >= 1000 &&
      obs->owned_colonies > 0U) {
    return ev_key('e', "europe_buy_replacement_ship");
  }

  /* Keep colony workers & construction tuned whenever a unit visits a colony */
  if (obs->unit_in_colony && obs->colony_needs_manage && !obs->unit_is_combat) {
    return ev_key('c', "manage_colony_workers_and_build");
  }

  /* ---- Combat Units (Soldiers, Dragoons, Artillery) ---- */
  if (obs->unit_is_combat) {
    /* 0. Mount Soldiers/Continentals into Dragoons/Continental Cavalry if colony has 50+ Horses! */
    if (obs->unit_in_colony && obs->colony_can_arm) {
      return ev_key('a', "mount_soldier_with_horses");
    }
    /* 1. CRITICAL COLONIZATION TACTIC (verified against REAL ovl_16 + seg001!):
     *    - During PEACETIME (!independence_declared): NEVER step out of a fortified
     *      colony to attack rival AIs in open terrain! Force them to attack our Fort.
     *    - During WAR OF INDEPENDENCE:
     *        * Non-Artillery units (Soldiers/Dragoons/Continental Army/Cavalry) inside
     *          a Fort can ambush adjacent landed REF units WITHOUT leaving the Fort
     *          (ovl_16:1602 keeps attacker on its tile!), gaining +50% attacker bonus
     *          + forest/hill ambush bonus (DS:0x8D04) and denying the King's +50%
     *          colony-assault bonus!
     *        * Artillery (type 11) stays defensive inside the Fort (ovl_16:1283 applies
     *          -75% open-terrain penalty to Artillery attacking unfortified targets!)
     *          and only sorties when surplus garrison >= 7! */
    int safe_to_attack = (!obs->unit_in_colony) ||
                         (obs->independence_declared && obs->unit_type != 11U);
    /* Never leave a Fort into open terrain while REF waves are still arriving in Europe,
     * unless we have overwhelming surplus garrison (>= 8 non-Artillery, or >= 10 Artillery)
     * or Europe reserves are exhausted! */
    int safe_to_sortie = (obs->independence_declared &&
                          ((obs->ref_reserves_europe == 0U && obs->colony_garrison_count >= 3U) ||
                           (obs->unit_type != 11U && obs->colony_garrison_count >= 8U) ||
                           obs->colony_garrison_count >= 10U));
    if (obs->dir_attack_ref >= 0 && safe_to_attack) {
      return ev_move((int)obs->dir_attack_ref, "attack_adjacent_enemy");
    }
    if (obs->independence_declared) {
      /* 2. Units OUTSIDE a colony: reinforce threatened fort (or retreat Artillery into
       *    nearest Fort so it never fights at -75% open-terrain penalty!), else intercept REF. */
      if (!obs->unit_in_colony) {
        if (obs->dir_to_threatened_colony >= 0 && obs->ref_reserves_europe > 0U) {
          int d = (int)obs->dir_to_threatened_colony;
          if (obs->dir_move_score[d] > -900) {
            return ev_move(d, "reinforce_threatened_port");
          }
        }
        if (obs->unit_type == 11U && obs->dir_to_nearest_colony >= 0 &&
            obs->ref_reserves_europe > 0U) {
          int d = (int)obs->dir_to_nearest_colony;
          if (obs->dir_move_score[d] > -900) {
            return ev_move(d, "artillery_garrison_fort");
          }
        }
        if (obs->ref_units_on_map > 0U && obs->dir_to_nearest_ref >= 0) {
          int d = (int)obs->dir_to_nearest_ref;
          if (obs->dir_move_score[d] > -900) {
            return ev_move(d, "intercept_ref_wave");
          }
        }
      } else if (obs->ref_units_on_map > 0U && safe_to_sortie && obs->dir_to_nearest_ref >= 0) {
        int d = (int)obs->dir_to_nearest_ref;
        if (obs->dir_move_score[d] > -900) {
          return ev_move(d, "sortie_against_ref");
        }
      }
    } else if (obs->colony_under_threat && !obs->unit_in_colony && obs->dir_to_threatened_colony >= 0) {
      int d = (int)obs->dir_to_threatened_colony;
      if (obs->dir_move_score[d] > -900) {
        return ev_move(d, "defend_threatened_colony");
      }
    }
    /* Peacetime or awaiting next REF wave: garrison least-defended coastal colony & fortify! */
    if (!obs->unit_in_colony && obs->dir_to_nearest_colony >= 0) {
      int d = (int)obs->dir_to_nearest_colony;
      if (obs->dir_move_score[d] > -900) {
        return ev_move(d, "march_to_garrison");
      }
    }
    if (obs->unit_in_colony && obs->colony_needs_manage) {
      return ev_key('c', "garrison_tune_colony");
    }
    if (obs->unit_order != 6U) {
      return ev_key('f', "fortify_garrison");
    }
    return ev_simple(COL_INPUT_SPACE, "garrison_hold");
  }

  /* 1. Active trade-route unit: step its automated route directly */
  if (obs->unit_order == 2) {
    return ev_key('t', "step_active_trade_route");
  }

  /* 2. Ship logic: Europe trade/recruitment, troop transport, cargo shuttle */
  if (is_ship_type(obs->unit_type)) {
    uint16_t art_cost = (obs->artillery_price >= 500U) ? obs->artillery_price : 500U;
    int can_buy_troop = (!obs->independence_declared && obs->military_units < 26U &&
                         (obs->treasury >= (int32_t)art_cost || obs->treasury >= 2000));
    if (obs->unit_in_europe) {
      /* 1. ALWAYS sell all export cargo first (even if immigrants/troops are on the dock!) */
      if (obs->unit_has_export_cargo) {
        return ev_key('u', "ship_europe_sell");
      }
      /* 2. Buy 1 hold of 100 Tools (~200g -> builds Fort +150% or 2.5 Domestic Artillery!)
       *    FIRST whenever Artillery costs >= 900g OR when we have enough gold to buy BOTH
       *    Artillery + 100 Tools on the same crossing (treasury >= art_cost + 350)! */
      if (!obs->independence_declared &&
          (art_cost >= 900U ||
           (obs->fortified_colonies < obs->owned_colonies && obs->treasury >= (int32_t)art_cost + 350)) &&
          obs->treasury >= 350 && !obs->unit_has_import_cargo && obs->unit_free_slots > 0U) {
        return ev_key('l', "ship_europe_buy_tools_first");
      }
      /* 3. Buy Artillery / Veteran Soldiers (or a 2nd Merchantman!) while ship has room */
      if (can_buy_troop && obs->unit_free_slots > 0U) {
        return ev_key('k', "ship_europe_buy_troops");
      }
      /* 4. Buy 1 hold of Tools/Muskets with leftover gold */
      if (!obs->independence_declared && obs->treasury >= 350 &&
          !obs->unit_has_import_cargo && obs->unit_free_slots > 0U) {
        return ev_key('l', "ship_europe_buy_war_supplies");
      }
      return ev_key('e', "ship_europe_depart");
    }
    /* Carrying troops/passengers -> deliver into own coastal port if >=2 colonies
     * (or if >=1 colony and turn >= 12 so Europe-bought Artillery/Veterans unload
     * right into our port!), otherwise sail WEST & make landfall on coastal land! */
    if (obs->unit_has_passengers) {
      if ((obs->owned_colonies >= 2U || (obs->owned_colonies >= 1U && obs->turn >= 12U)) &&
          obs->dir_to_nearest_colony >= 0) {
        int d = (int)obs->dir_to_nearest_colony;
        if (obs->dir_move_score[d] > -900) {
          return ev_move(d, "ship_deliver_troops_to_port");
        }
      }
      if (obs->best_landfall_dir >= 0) {
        return ev_move((int)obs->best_landfall_dir, "ship_make_landfall");
      }
      if (obs->owned_colonies == 0U) {
        /* Sail west across the 1492 Atlantic (dir 6=W, 7=NW, 5=SW) to discover the New World! */
        static const int west_dirs[3] = { 6, 7, 5 };
        int k;
        for (k = 0; k < 3; ++k) {
          if (obs->dir_move_score[west_dirs[k]] > -900) {
            return ev_move(west_dirs[k], "ship_sail_west_1492");
          }
        }
      }
    }
    /* Docked at own colony: unload imported Tools/Muskets first, then load export cargo!
     * If this port is empty but another coastal port has exports/needs Tools, sail there! */
    if (obs->unit_in_colony) {
      /* During War of Independence, IMMEDIATELY evacuate unarmed merchant ships out of
       * coastal Fort harbors onto open water (in 1994 ovl_16:1675, a Man-O-War sinking
       * a docked ship invokes ov16_resolve_unit_chain on the whole tile!). */
      if (obs->independence_declared) {
        if (obs->dir_to_high_seas >= 0 && obs->dir_move_score[obs->dir_to_high_seas] > -900) {
          return ev_move((int)obs->dir_to_high_seas, "ship_evacuate_war_harbor");
        }
        {
          int d;
          for (d = 0; d < 8; ++d) {
            if (obs->dir_move_score[d] == 10) {
              return ev_move(d, "ship_evacuate_any_ocean");
            }
          }
        }
      }
      if (obs->unit_has_import_cargo) {
        if (obs->dist_to_nearest_colony > 0 && obs->dir_to_nearest_colony >= 0) {
          int d = (int)obs->dir_to_nearest_colony;
          if (obs->dir_move_score[d] > -900) return ev_move(d, "ship_carry_tools_to_needy_port");
        }
        return ev_key('u', "ship_deliver_tools_to_colony");
      }
      if (obs->unit_free_slots > 0U && obs->colony_has_cargo) {
        return ev_key('l', "ship_load_colony_cargo");
      }
      /* Sail to Europe as soon as we have exports loaded OR enough gold for Artillery! */
      if (!obs->independence_declared &&
          (obs->unit_has_export_cargo || can_buy_troop) &&
          obs->dir_to_high_seas >= 0) {
        int d = (int)obs->dir_to_high_seas;
        if (obs->dir_move_score[d] > -900) {
          return ev_move(d, "ship_sail_to_europe");
        }
      }
      /* Before sailing empty for Tools, check if another coastal port has exports waiting! */
      if (!obs->independence_declared && obs->dist_to_nearest_colony > 0 &&
          obs->dir_to_nearest_colony >= 0) {
        int d = (int)obs->dir_to_nearest_colony;
        if (obs->dir_move_score[d] > -900) {
          return ev_move(d, "ship_sail_to_export_port");
        }
      }
      /* No exports anywhere, but colonies need Tools & we can afford 100 Tools in Europe! */
      if (!obs->independence_declared && obs->empire_needs_war_supplies &&
          obs->dir_to_high_seas >= 0) {
        int d = (int)obs->dir_to_high_seas;
        if (obs->dir_move_score[d] > -900) {
          return ev_move(d, "ship_fetch_tools_europe");
        }
      }
      /* Wait in port until export cargo accumulates or war ends */
      return ev_simple(COL_INPUT_SPACE, "ship_wait_in_port");
    }
    /* During War of Independence, keep merchant ships safely offshore away from ports */
    if (obs->independence_declared && !obs->unit_has_passengers) {
      if (obs->dist_to_nearest_colony <= 2 && obs->dir_to_high_seas >= 0 &&
          obs->dir_move_score[obs->dir_to_high_seas] > -900) {
        return ev_move((int)obs->dir_to_high_seas, "ship_clear_coast_war");
      }
      return ev_simple(COL_INPUT_SPACE, "ship_hold_offshore_war");
    }
    /* On open water: return to port if carrying imported Tools/Muskets (peacetime only)! */
    if (!obs->independence_declared && obs->unit_has_import_cargo &&
        obs->dir_to_nearest_colony >= 0 && obs->dist_to_nearest_colony > 0) {
      int d = (int)obs->dir_to_nearest_colony;
      if (obs->dir_move_score[d] > -900) {
        return ev_move(d, "ship_deliver_imports");
      }
    }
    /* Head to Europe if carrying exports, enough gold for Artillery, or fetching affordable Tools! */
    if (!obs->independence_declared &&
        (obs->unit_has_export_cargo || can_buy_troop || obs->empire_needs_war_supplies) &&
        obs->dir_to_high_seas >= 0) {
      int d = (int)obs->dir_to_high_seas;
      if (obs->dir_move_score[d] > -900) {
        return ev_move(d, "ship_head_high_seas");
      }
    }
    /* Otherwise sail toward own coastal colony to pick up cargo/troops */
    if (obs->dir_to_nearest_colony >= 0 && obs->dist_to_nearest_colony > 0) {
      int d = (int)obs->dir_to_nearest_colony;
      if (obs->dir_move_score[d] > -900) {
        return ev_move(d, "ship_return_to_port");
      }
    }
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
      int d = (int)obs->dir_to_nearest_colony;
      if (obs->dir_move_score[d] > -900) return ev_move(d, "wagon_to_colony");
    }
    {
      int d = pick_best_move_dir(ap, obs);
      if (d >= 0) return ev_move(d, "wagon_roam");
    }
    return ev_simple(COL_INPUT_SPACE, "wagon_wait");
  }

  /* 4. Free Colonists inside a colony: arm as Soldiers/Dragoons or join workforce!
   *    If we still want more colonies (< target_colonies && turn < 120) and this colony
   *    already has pop >= 4, walk out to found our next coastal colony instead of joining! */
  if (obs->unit_type == 0U && obs->unit_in_colony) {
    if (obs->colony_can_arm && obs->military_units < 28U) {
      return ev_key('a', "arm_colonist_muskets");
    }
    if (obs->colony_needs_worker &&
        ((int)obs->owned_colonies >= ap->cfg.target_colonies || obs->turn >= 120U)) {
      return ev_key('j', "join_colony_workforce");
    }
  }

  /* 5. Eligible colonist: found a colony on a strong coastal+forest site (early expansion phase) */
  if (obs->unit_can_found && !obs->independence_declared) {
    int want_colony = (obs->owned_colonies == 0 && (obs->current_site_score >= 30 || obs->turn >= 20U)) ||
                      ((int)obs->owned_colonies < ap->cfg.target_colonies &&
                       obs->turn < 120U &&
                       obs->current_site_score >= 25 &&
                       obs->dist_to_nearest_colony >= 3);
    if (want_colony) {
      return ev_key('b', "found_colony");
    }
  }

  /* 6. Pioneer: improve tiles near colonies (road first, then clear/plow) */
  if (obs->unit_can_road && obs->dist_to_nearest_colony <= 2) {
    return ev_key('r', "pioneer_build_road");
  }
  if (obs->unit_can_plow && obs->dist_to_nearest_colony <= 2) {
    return ev_key('p', "pioneer_clear_or_plow");
  }

  /* 7. Extra Free Colonists walk to nearest colony to join or arm */
  if (obs->unit_type == 0U && obs->owned_colonies >= (uint16_t)ap->cfg.target_colonies &&
      obs->dir_to_nearest_colony >= 0 && obs->dist_to_nearest_colony > 0) {
    int d = (int)obs->dir_to_nearest_colony;
    if (obs->dir_move_score[d] > -900) return ev_move(d, "colonist_to_colony");
  }

  /* 8. Otherwise explore toward the highest-scoring adjacent tile */
  {
    int d = pick_best_move_dir(ap, obs);
    if (d >= 0) return ev_move(d, "unit_explore");
  }
  return ev_simple(COL_INPUT_SPACE, "unit_skip");
}
