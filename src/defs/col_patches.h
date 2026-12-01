#ifndef COL_PATCHES_H
#define COL_PATCHES_H

/* Toggleable bugfix patches for Sid Meier's Colonization (1994 DOS & Native C).
 *
 * By default (no COL_PATCH_* macros defined), all modules compile 100%
 * byte-identically to stock 1994 VICEROY.EXE.
 *
 * Enable individual patches via -DCOL_PATCH_<NAME> (in Clang/GCC or CASM v2),
 * or enable the full curated bugfix suite via -DCOL_PATCH_ALL:
 *
 *   COL_PATCH_TRADE_ROUTE_DELETE_REINDEX   (ovl_18) Fix route deletion clobbering stop index instead of route index
 *   COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT (ovl_08) Only enforce Europe boycotts at Europe stops (fixes domestic & stale-nation bleed)
 *   COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW   (ovl_08) Saturate weight*stock at 32767 instead of wrapping mod 65536
 *   COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL   (ovl_08) Allow automated trade routes to top off partially filled holds
 *   COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD  (ovl_18+ovl_08) Clear unit orders on 0-stop route & guard % stop_count divide-by-zero
 *   COL_PATCH_COMBAT_PROMOTION_RANGE       (ovl_16) Clamp promotion_range >= 1 for Petty Criminals/Servants on high difficulty
 *   COL_PATCH_COMBAT_RNG_FAIR              (ovl_16) Best-of-3 fair combat RNG (preserves 50/50 parity, cuts extreme upsets)
 *   COL_PATCH_PATHFINDING_PREFER_STRAIGHT  (ovl_19) Prefer straight (N/E/S/W) over diagonal steps when total path cost ties
 *   COL_PATCH_REF_SURRENDER_DEADLOCK       (ovl_03+ovl_06) Fix all 4 REF surrender soft-lock bugs (stuck MoW, sea-lane==1, warship cap leak, ocean-stranded REF land units)
 *   COL_PATCH_VISITED_VILLAGES_INFO        (ovl_11+ovl_12+ovl_21+ovl_01) Remember visited native villages, show visited map badge & retained specialty/desired trade good
 *   COL_PATCH_TRADE_ROUTES_EXTENDED        (ovl_08+ovl_18) 64 trade routes, 16 commodities/stop, smart begin/end-of-turn load/unload, and Suggest Route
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
#ifndef COL_PATCH_REF_SURRENDER_DEADLOCK
#define COL_PATCH_REF_SURRENDER_DEADLOCK 1
#endif
#ifndef COL_PATCH_VISITED_VILLAGES_INFO
#define COL_PATCH_VISITED_VILLAGES_INFO 1
#endif
#ifndef COL_PATCH_TRADE_ROUTES_EXTENDED
#define COL_PATCH_TRADE_ROUTES_EXTENDED 1
#endif
#endif

#endif /* COL_PATCHES_H */
