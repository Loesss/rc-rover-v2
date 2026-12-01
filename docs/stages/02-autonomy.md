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
