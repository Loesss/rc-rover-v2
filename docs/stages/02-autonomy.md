# Stage 2. Autonomy

Goal: the rover drives missions by itself, returns home on link loss,
stays inside a geofence and protects the battery.

| Half             | Status      |
| ---------------- | ----------- |
| Desk (SITL)      | in progress |
| Real (car + GPS) | not started |

## Step 1. QGroundControl + SITL

**What:** ArduPilot Rover SITL runs on the Mac; QGroundControl connects to it.

**Why:** QGroundControl is the ground station used with the real car, so all
work on the desk happens in the same tool.

**How to reproduce:**

```bash
./sitl/run_sitl.sh       # SITL with its own working dir in sitl/run/
# open QGroundControl: it connects automatically on UDP 14550
```

**How it connects:** SITL → MAVProxy → UDP 14550 → QGroundControl;
UDP 14551 is left free for pymavlink scripts.

**Result:** the rover appears on the map; MAVLink Inspector shows HEARTBEAT at 1 Hz,
GLOBAL_POSITION_INT, SYS_STATUS and VFR_HUD.

![QGroundControl connected to SITL](images/02-qgc-sitl.png)

## Step 2. Mission planned in QGroundControl

**What:** a square mission drawn on the map in QGroundControl, uploaded to the
autopilot and driven in AUTO mode, ending with Return to Launch.

**Why:** on the real car missions are planned in QGroundControl, not typed by hand.
Saving them as `.plan` files keeps routes in git next to the code.

**How to reproduce:**

1. `./sitl/run_sitl.sh`, open QGroundControl.
2. Plan → File → Open → `sitl/missions/square.plan` → Upload.
3. Fly → Arm → mode Auto.

**How it works:** QGroundControl uploads the mission with the MAVLink mission
protocol (`MISSION_COUNT` → `MISSION_ITEM_INT` × N → `MISSION_ACK`).
The mission is stored in the autopilot, so it keeps running even if the ground
station disconnects. Waypoints are `MAV_CMD_NAV_WAYPOINT` (16), the last item is
`MAV_CMD_NAV_RETURN_TO_LAUNCH` (20).

**Result:** the rover drove the square and returned home.

![Square mission in QGroundControl](images/02-mission-square.png)
