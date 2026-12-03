#ifndef COL_PATCHES_H
#define COL_PATCHES_H

/* Toggleable bugfix & feature patches for Sid Meier's Colonization (1994 DOS & Native C).
 *
 * By default (no COL_PATCH_* macros defined), all modules compile 100%
 * byte-identically to stock 1994 VICEROY.EXE.
 *
 * Enable individual patches via -DCOL_PATCH_<NAME> (in Clang/GCC or CASM v2),
 * enable a feature track via -DCOL_PATCH_AUTOMATION / -DCOL_PATCH_EMPIRE /
 * -DCOL_PATCH_LIMITS, or enable the full suite via -DCOL_PATCH_ALL:
 *
 * ── Core Bugfixes & Mechanics ─────────────────────────────────────────────
 *   COL_PATCH_TRADE_ROUTE_DELETE_REINDEX   (ovl_18) Fix route deletion clobbering stop index instead of route index
 *   COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT (ovl_08) Only enforce Europe boycotts at Europe stops (fixes domestic & stale-nation bleed)
 *   COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW   (ovl_08) Saturate weight*stock at 32767 instead of wrapping mod 65536
 *   COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL   (ovl_08) Allow automated trade routes to top off partially filled holds
 *   COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD  (ovl_18+ovl_08) Clear unit orders on 0-stop route & guard % stop_count divide-by-zero
 *   COL_PATCH_COMBAT_PROMOTION_RANGE       (ovl_16) Clamp promotion_range >= 1 for Petty Criminals/Servants on high difficulty
 *   COL_PATCH_COMBAT_RNG_FAIR              (ovl_16) Best-of-3 fair combat RNG (preserves 50/50 parity, cuts extreme upsets)
 *   COL_PATCH_PATHFINDING_PREFER_STRAIGHT  (ovl_19) Prefer straight (N/E/S/W) over diagonal steps when total path cost ties
 *
 * ── Track A: Unit Automation (COL_PATCH_AUTOMATION) ───────────────────────
 *   COL_PATCH_TRADE_ROUTE_WAREHOUSE_GUARD  (ovl_08) Cap domestic trade-route unloading at destination warehouse capacity
 *   COL_PATCH_TRADE_ROUTE_SMART_WAIT       (ovl_08) Automated trade units wait at stop if nothing to load/unload instead of shuttling empty
 *   COL_PATCH_AUTO_PIONEER                 (ovl_01+ovl_08) Auto-pioneer chains road/plow/clear around friendly colonies
 *   COL_PATCH_AUTO_SCOUT                   (ovl_01+ovl_08) Auto-scout explores nearest unexplored tile and wakes on adjacent enemies
 *   COL_PATCH_AUTO_REPAIR_AND_PATROL       (ovl_01+ovl_08) Damaged ships auto-route to nearest Drydock/Shipyard; sentries wake on hostiles
 *
 * ── Track B: Large Colony Empire Management (COL_PATCH_EMPIRE) ────────────
 *   COL_PATCH_COLONY_AUTO_BUILD            (ovl_03) Auto-queue next logical infrastructure building upon build completion
 *   COL_PATCH_CUSTOM_HOUSE_SMART_RESERVE   (ovl_03) Keep raw-material reserve for active factory workers & never stall on one boycotted good
 *   COL_PATCH_COLONY_AUTO_ASSIGN           (ovl_02+ovl_03) Auto-assign/optimize colony workers (specialists & food/manufacturing balance)
 *   COL_PATCH_COLONY_SPOILAGE_GUARD        (ovl_03) Guard against silent warehouse spoilage (>90% cap) by shifting surplus workers / throttling
 *   COL_PATCH_EMPIRE_ADVISOR_JUMP          (ovl_05+ovl_02) Cycle directly to colonies needing attention & bulk Custom House export defaults
 *   COL_PATCH_COLONY_AUTO_SETTINGS         (ovl_02+ovl_03) Per-colony automation flags in Colony+0x8F + Colony Screen hotkeys & HUD badge
 *   COL_PATCH_COLONY_LOGISTICS_NET         (ovl_18+ovl_08) Auto-wire trade routes between Feeder/Hub/Port colonies across the empire network
 *   COL_PATCH_PEACEFUL_SANDBOX             (ovl_12+ovl_13+ovl_16) Opt-in peaceful economy mode (disables AI/Native/REF hostilities; NOT in COL_PATCH_ALL)
 *
 * ── Track C: Expanded Unit & Empire Limits (COL_PATCH_LIMITS) ─────────────
 *   COL_PATCH_EXPANDED_NATION_UNIT_CAP     (seg001) Lift per-nation unit cap 200->254 & AI reserve 292->298 (0-byte DOS resident delta)
 *   COL_PATCH_EXPANDED_UNIT_LIMIT          (seg001+ovl_01+ovl_18) Expand global unit/colony/route limits (1024/128/48 native; safe DGROUP max DOS)
 *   COL_PATCH_EXPANDED_WAREHOUSE_TIERS     (seg002) Double warehouse capacity tiers 100/200/300 -> 200/400/600 (0-byte DOS resident delta)
 */

#ifdef COL_PATCH_ALL
#ifndef COL_PATCH_TRADE_ROUTE_DELETE_REINDEX
#define COL_PATCH_TRADE_ROUTE_DELETE_REINDEX 1
#endif
#ifndef COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT
#define COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT 1
#endif
#ifndef COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW
#define COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW 1
#endif
#ifndef COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL
#define COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL 1
#endif
#ifndef COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD
#define COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD 1
#endif
#ifndef COL_PATCH_COMBAT_PROMOTION_RANGE
#define COL_PATCH_COMBAT_PROMOTION_RANGE 1
#endif
#ifndef COL_PATCH_COMBAT_RNG_FAIR
#define COL_PATCH_COMBAT_RNG_FAIR 1
#endif
#ifndef COL_PATCH_PATHFINDING_PREFER_STRAIGHT
#define COL_PATCH_PATHFINDING_PREFER_STRAIGHT 1
#endif
#ifndef COL_PATCH_AUTOMATION
#define COL_PATCH_AUTOMATION 1
#endif
#ifndef COL_PATCH_EMPIRE
#define COL_PATCH_EMPIRE 1
#endif
#ifndef COL_PATCH_LIMITS
#define COL_PATCH_LIMITS 1
#endif
#endif

#ifdef COL_PATCH_AUTOMATION
#ifndef COL_PATCH_TRADE_ROUTE_WAREHOUSE_GUARD
#define COL_PATCH_TRADE_ROUTE_WAREHOUSE_GUARD 1
#endif
#ifndef COL_PATCH_TRADE_ROUTE_SMART_WAIT
#define COL_PATCH_TRADE_ROUTE_SMART_WAIT 1
#endif
#ifndef COL_PATCH_AUTO_PIONEER
#define COL_PATCH_AUTO_PIONEER 1
#endif
#ifndef COL_PATCH_AUTO_SCOUT
#define COL_PATCH_AUTO_SCOUT 1
#endif
#ifndef COL_PATCH_AUTO_REPAIR_AND_PATROL
#define COL_PATCH_AUTO_REPAIR_AND_PATROL 1
#endif
#endif

#ifdef COL_PATCH_EMPIRE
#ifndef COL_PATCH_COLONY_AUTO_BUILD
#define COL_PATCH_COLONY_AUTO_BUILD 1
#endif
#ifndef COL_PATCH_CUSTOM_HOUSE_SMART_RESERVE
#define COL_PATCH_CUSTOM_HOUSE_SMART_RESERVE 1
#endif
#ifndef COL_PATCH_COLONY_AUTO_ASSIGN
#define COL_PATCH_COLONY_AUTO_ASSIGN 1
#endif
#ifndef COL_PATCH_COLONY_SPOILAGE_GUARD
#define COL_PATCH_COLONY_SPOILAGE_GUARD 1
#endif
#ifndef COL_PATCH_EMPIRE_ADVISOR_JUMP
#define COL_PATCH_EMPIRE_ADVISOR_JUMP 1
#endif
#ifndef COL_PATCH_COLONY_AUTO_SETTINGS
#define COL_PATCH_COLONY_AUTO_SETTINGS 1
#endif
#ifndef COL_PATCH_COLONY_LOGISTICS_NET
#define COL_PATCH_COLONY_LOGISTICS_NET 1
#endif
#endif

#ifdef COL_PATCH_LIMITS
#ifndef COL_PATCH_EXPANDED_NATION_UNIT_CAP
#define COL_PATCH_EXPANDED_NATION_UNIT_CAP 1
#endif
#ifndef COL_PATCH_EXPANDED_UNIT_LIMIT
#define COL_PATCH_EXPANDED_UNIT_LIMIT 1
#endif
#ifndef COL_PATCH_EXPANDED_WAREHOUSE_TIERS
#define COL_PATCH_EXPANDED_WAREHOUSE_TIERS 1
#endif
#endif /* COL_PATCH_LIMITS */

/* Expanded global & per-nation unit capacity (relocates Unit[] to DS:0xA900..0xEA9F,
 * 600 * 28 = 16,800 bytes — fits inside DOS 64KB DS and stays 100% .SAV-compatible). */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_NATION_UNIT_CAP) || defined(COL_PATCH_EXPANDED_UNIT_LIMIT)
#define COL_PATCH_MAX_UNITS          600
#define COL_PATCH_AI_UNIT_RESERVE    596
#define COL_PATCH_MAX_NATION_UNITS   500
#define COL_PATCH_UNIT_DS_BASE       0xA900u
#else
#define COL_PATCH_MAX_UNITS          300
#define COL_PATCH_AI_UNIT_RESERVE    292
#define COL_PATCH_MAX_NATION_UNITS   200
#define COL_PATCH_UNIT_DS_BASE       0x3144u
#endif

/* Per-colony persistent automation control byte stored in unused Colony+0x8F (aux_8f).
 * Saved & loaded automatically inside stock 202-byte Colony records (COLONY0*.SAV). */
#define COL_AUTO_BUILD_BIT      0x01U
#define COL_AUTO_ASSIGN_BIT     0x02U
#define COL_AUTO_SPOILAGE_BIT   0x04U
#define COL_AUTO_RESERVE_BIT    0x08U
#define COL_AUTO_ROLE_MASK      0x30U
#define COL_AUTO_ROLE_SHIFT     4
#define COL_AUTO_ROLE_MANUAL    0x00U
#define COL_AUTO_ROLE_FEEDER    0x10U
#define COL_AUTO_ROLE_HUB       0x20U
#define COL_AUTO_ROLE_PORT      0x30U
#define COL_AUTO_CONFIGURED_BIT 0x40U
#define COL_AUTO_DEFAULT_BITS   0x0FU

#endif /* COL_PATCHES_H */
