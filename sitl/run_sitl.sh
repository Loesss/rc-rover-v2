#!/usr/bin/env bash
# Start ArduPilot Rover SITL for this project.
#
#   ./sitl/run_sitl.sh                      simulator only (QGroundControl on UDP 14550)
#   BLACKPILL_PORT=/dev/cu.usbserial-0001 ./sitl/run_sitl.sh
#                                           + the desk module on SITL's SERIAL2
#   ./sitl/run_sitl.sh -w                   wipe parameters (desk.parm is applied again)
#
# Parameters, logs and terrain cache stay in sitl/run/ (git-ignored).
set -euo pipefail

ARDUPILOT_DIR="${ARDUPILOT_DIR:-$HOME/Documents/ardupilot}"
REPO_DIR="$(cd "$(dirname "$0")/.." && pwd)"
RUN_DIR="$REPO_DIR/sitl/run"
PARAMS="$REPO_DIR/sitl/params/desk.parm"

mkdir -p "$RUN_DIR"
source "$HOME/venv-ardupilot/bin/activate"
cd "$ARDUPILOT_DIR"

EXTRA=()
if [[ -n "${BLACKPILL_PORT:-}" ]]; then
  # Give SITL's SERIAL2 to the real USB-UART adapter wired to the Black Pill
  EXTRA+=(-A "--serial2=uart:${BLACKPILL_PORT}:115200")
  echo "Desk module on SERIAL2: ${BLACKPILL_PORT} @ 115200"
fi

# ${EXTRA[@]+...} keeps 'set -u' happy on macOS bash 3.2 when EXTRA is empty
Tools/autotest/sim_vehicle.py -v Rover \
  --use-dir="$RUN_DIR" \
  --add-param-file="$PARAMS" \
  ${EXTRA[@]+"${EXTRA[@]}"} "$@"
