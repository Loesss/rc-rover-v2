# Stage 2. Autonomy

| Half             | Status             |
| ---------------- | ------------------ |
| Desk (SITL)      | ✅ done 2026-12-02 |
| Real (car + GPS) | not started        |

## Desk half — what works

- **QGroundControl ↔ SITL:** `./sitl/run_sitl.sh`; QGroundControl connects on UDP 14550.
- **Missions:** planned in QGroundControl, saved in `sitl/missions/`, driven in AUTO with Return to Launch.
- **Manual control:** virtual joystick → `MANUAL_CONTROL` (RC override, 3 s timeout).
- **Failsafes:** link loss (GCS, 5 s) and low battery (10.5 V) → Hold. Tested by closing the
  ground stations and lowering `SIM_BATT_VOLTAGE`.
- **Geofence:** 40 m circle around home → Hold on breach.
- **Parameters in git:** `sitl/params/desk.parm`, loaded automatically by `run_sitl.sh`.
- **Logs:** `.BIN` files in `sitl/run/logs/`, analysed in UAV Log Viewer (plot.ardupilot.org).

## Notes

- Any ground station heartbeat keeps the link "alive": both QGroundControl and MAVProxy
  must be stopped to trigger the GCS failsafe.
- The battery failsafe stays latched after it triggers.
- Left for the real half: GPS outdoors, compass calibration, steering and speed tuning,
  failsafe thresholds for a 2S LiPo (~7 V).

![QGroundControl with SITL](images/02-qgc-sitl.png)
