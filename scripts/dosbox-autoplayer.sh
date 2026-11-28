#!/usr/bin/env bash
# Pipe live DOSBox-X Colonization state into the shared C autoplayer (`--mode=pipe`)
# and inject the returned normal UI-legal keyboard/mouse inputs back into DOSBox-X.
#
# Usage (from a repo with ./eval connected to a running DOSBox-X session):
#   bash scripts/dosbox-autoplayer.sh [STEPS] [DELAY_SEC] [SEED] [FUZZ_PCT]
#
# Strictly UI-legal: reads live memory via ./eval (read-only) and sends ONLY
# real keyboard / mouse events via IO.key() / IO.click().
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STEPS="${1:-50}"
DELAY="${2:-0.35}"
SEED="${3:-42}"
FUZZ="${4:-15}"
EVAL_BIN="${COLONIZE_EVAL:-$ROOT/eval}"
AUTOPLAYER_BIN="${COLONIZE_AUTOPLAYER:-$ROOT/out/autoplayer}"

if [ ! -x "$AUTOPLAYER_BIN" ]; then
  echo "Building $AUTOPLAYER_BIN..."
  make -C "$ROOT" autoplayer
fi

if [ ! -x "$EVAL_BIN" ]; then
  echo "ERROR: DOSBox-X ./eval bridge not found at '$EVAL_BIN' (set COLONIZE_EVAL=/path/to/eval)" >&2
  exit 1
fi

# Start persistent C autoplayer coprocess over stdin/stdout pipe
TMPFIFO_DIR="$(mktemp -d)"
trap 'rm -rf "$TMPFIFO_DIR"' EXIT
mkfifo "$TMPFIFO_DIR/in" "$TMPFIFO_DIR/out"
"$AUTOPLAYER_BIN" --mode=pipe --seed="$SEED" --fuzz="$FUZZ" <"$TMPFIFO_DIR/in" >"$TMPFIFO_DIR/out" &
AP_PID=$!
trap 'kill "$AP_PID" 2>/dev/null || true; rm -rf "$TMPFIFO_DIR"' EXIT
exec 3>"$TMPFIFO_DIR/in"
exec 4<"$TMPFIFO_DIR/out"

# Lua snippet that extracts a canonical "OBS ..." line from live DOSBox-X memory (read-only)
read -r -d '' LUA_OBS <<'EOF' || true
local D = require("defs")
local IO = require("col_io")
local S = require("col_state")
local h = G.head[0]
local nat = D.human_nation()
local scr = 0
if IO.is_colony_view and IO.is_colony_view() then scr = 3
elseif IO.is_europe and IO.is_europe() then scr = 4
elseif S.has_dialog and S.has_dialog() then scr = 5
end
local au = tonumber(h.active_unit)
if au == 65535 then au = -1 end
local owned, fcols, total_pop, reb_sum = 0, 0, 0, 0
for i = 0, tonumber(h.colony_count) - 1 do
  local c = G.colonies[i]
  if c.nation == nat and c.population > 0 then
    owned = owned + 1
    total_pop = total_pop + tonumber(c.population)
    local b0 = tonumber(c.buildings[0])
    if (b0 % 8) > 0 then fcols = fcols + 1 end
    local rdiv = tonumber(c.rebel_divisor)
    if rdiv > 0 then
      reb_sum = reb_sum + math.floor(tonumber(c.rebel_dividend) * 100 / rdiv) * tonumber(c.population)
    end
  end
end
local greb = (total_pop > 0) and math.floor(reb_sum / total_pop) or 0
local mil = 0
for i = 0, tonumber(h.unit_count) - 1 do
  local u = G.units[i]
  if (tonumber(u.owner) % 16) == nat then
    local t = tonumber(u.type)
    if t == 1 or t == 4 or t == 6 or t == 7 or t == 8 or t == 9 or t == 11 then mil = mil + 1 end
  end
end
local ut, ux, uy, uord, uholds, ucap, ucomb = 0, 0, 0, 0, 0, 0, 0
local uwater, uincol, uineur, upass, ufound, uplow, uroad, colcargo = 0, 0, 0, 0, 0, 0, 0, 0
local sitescore, landfall, dircol, dirsea, distcol = 0, -1, -1, -1, 999
local ds = { 10, 10, 10, 10, 10, 10, 10, 10 }
if au >= 0 and au < tonumber(h.unit_count) then
  local u = G.units[au]
  ut, ux, uy, uord = tonumber(u.type), tonumber(u.x), tonumber(u.y), tonumber(u.order)
  uholds = tonumber(u.holds_occupied)
  ucap = (ut == 12 or ut == 13 or ut == 16) and 2 or ((ut == 14 or ut == 17) and 4 or ((ut == 15 or ut == 18) and 6 or 0))
  ucomb = (ut == 1 or ut == 4 or ut == 6 or ut == 7 or ut == 8 or ut == 9 or ut == 11) and 1 or 0
  if ux > 200 then uineur = 1 else
    uwater = D.is_ocean(G.map_terrain[uy * G.map_width + ux]) and 1 or 0
    if uwater == 0 and (ut == 0 or ut == 2) then ufound = 1; sitescore = 30 end
    if uwater == 0 and ut == 2 then uplow = 1; uroad = 1 end
  end
end
return string.format(
  "OBS %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
  scr, tonumber(h.turn), tonumber(h.year), nat, 0,
  tonumber(h.colony_count), owned, tonumber(h.unit_count), 0,
  au, ut, ux, uy, uord, uholds, ucap,
  uwater, uincol, uineur, upass, ufound, uplow, uroad,
  colcargo, sitescore, landfall, dircol, dirsea, distcol,
  ds[1], ds[2], ds[3], ds[4], ds[5], ds[6], ds[7], ds[8],
  greb, 0, 0, 0, mil, fcols, 0, 0, ucomb, -1, 999, -1)
EOF

DIR_KEYS=(up pgup right pgdn down end left home)

for ((i=1; i<=STEPS; i++)); do
  obs="$("$EVAL_BIN" "$LUA_OBS" | grep '^OBS ' | head -n 1 || true)"
  if [ -z "$obs" ]; then
    echo "[$i/$STEPS] No OBS from DOSBox-X; waiting..."
    sleep "$DELAY"
    continue
  fi

  printf '%s\n' "$obs" >&3
  read -r cmd <&4
  echo "[$i/$STEPS] -> $cmd"

  case "$cmd" in
    MOVE\ *)
      dir="${cmd#MOVE }"
      key="${DIR_KEYS[$dir]}"
      "$EVAL_BIN" "local IO=require('col_io'); IO.key('$key'); return 'ok'" >/dev/null
      ;;
    KEY\ *)
      key="${cmd#KEY }"
      "$EVAL_BIN" "local IO=require('col_io'); IO.key('$key'); return 'ok'" >/dev/null
      ;;
    CLICK\ *)
      read -r _ cx cy <<<"$cmd"
      "$EVAL_BIN" "local IO=require('col_io'); IO.click($cx, $cy); return 'ok'" >/dev/null
      ;;
  esac
  sleep "$DELAY"
done

printf 'QUIT\n' >&3
exec 3>&-
exec 4<&-
wait "$AP_PID" || true
echo "DOSBox-X autoplayer completed $STEPS steps."
