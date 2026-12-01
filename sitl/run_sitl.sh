#!/usr/bin/env bash
# Start ArduPilot Rover SITL with this project's own working directory,
# so its parameters (eeprom), logs and settings stay inside sitl/run/.
set -euo pipefail

ARDUPILOT_DIR="${ARDUPILOT_DIR:-$HOME/Documents/ardupilot}"
REPO_DIR="$(cd "$(dirname "$0")/.." && pwd)"
RUN_DIR="$REPO_DIR/sitl/run"

mkdir -p "$RUN_DIR"
source "$HOME/venv-ardupilot/bin/activate"
cd "$ARDUPILOT_DIR"

# Extra arguments are passed through, e.g. ./sitl/run_sitl.sh -w to wipe parameters
Tools/autotest/sim_vehicle.py -v Rover --console --map --use-dir="$RUN_DIR" "$@"