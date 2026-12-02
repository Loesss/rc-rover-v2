# Stage 2. Autonomy

| Half | Status |
|---|---|
| Desk (SITL) | ✅ done 2026-12-02 |
| Real (car + GPS) | not started |

## Desk half — what works

- **QGroundControl ↔ SITL:** `./sitl/run_sitl.sh`; QGroundControl connects on UDP 14550.
- **Missions:** planned in QGroundControl, saved in `sitl/missions/`, driven in AUTO with Return to Launch.
- **Manual control:** virtual joystick → `MANUAL_CONTROL` (RC override, 3 s timeout).
- **Failsafes:** link loss (GCS, 5 s) and low battery (10.5 V) → Hold.
- **Geofence:** 40 m circle around home → Hold on breach.
- **Parameters in git:** `sitl/params/desk.parm`, applied by `run_sitl.sh`.
- **Logs:** `.BIN` in `sitl/run/logs/`, analysed in UAV Log Viewer (plot.ardupilot.org).

## Notes

- Any ground station heartbeat keeps the GCS link alive; QGroundControl and MAVProxy must both stop.
- The battery failsafe stays latched once triggered.
- For the real half: GPS outdoors, compass calibration, tuning, LiPo 2S thresholds (~7 V).
