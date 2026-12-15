# Hexapod (Lynxmotion Phoenix) on ESP32-S3 N16R8 + 2x PCA9685, Wi-Fi control

PlatformIO project. Build: `pio run`, upload: `pio run -t upload`, serial monitor 115200.

Confirmed by Mariam: PCA9685 #1 = 0x40 (right legs), #2 = 0x41 (left legs), SDA = GPIO 8, SCL = GPIO 9, ESP makes its own Wi-Fi network "Hexapod" (password in src/Hex_Cfg.h), leg dimensions same as original.
Removed: PS2 controller, SSC32, buzzer, battery monitor, GP sequence player.

Servo numbering (src/Hex_Cfg.h): numbers 0-15 = board 0 channel, 16-31 = board 1 channel minus 16.
Right legs: RR 0/1/2, RM 4/5/6, RF 8/9/10 (board 0). Left legs: LR 16/17/18, LM 20/21/22, LF 24/25/26 (board 1, channels 0-2, 4-6, 8-10).

Use: connect to Wi-Fi "Hexapod", open http://192.168.4.1, press Power, drive with the sticks.
Failsafe: no message for 0.5 s stops walking, 2.5 s switches the robot off.

First power-up (legs off the ground, servo horns not fixed): check serial prints both PCA9685 boards OK, press Power and see servos go to centre. If all are off-centre the same way, tune PCA_OSC_HZ. Check inversion and min/max in Hex_Cfg.h.
Build verified 2026-12-01: `pio run` succeeded for BOTH envs (PlatformIO 6.2.0, espressif32) - esp32s3 and esp32s3_ota. OTA firmware 1,136,692 bytes, RAM 17.3%, Flash 17.3%. NOT tested on real hardware yet - test it lifted first, then on turf.
OTA upload: after one USB upload, flash new versions over Wi-Fi with `pio run -e esp32s3_ota -t upload` while on the Hexapod Wi-Fi (192.168.4.1). ArduinoOTA runs in loop().

## Power Wave (default gait, 2026-12-01, applied to try_three)

Default gait is now **Power Wave (GaitType 4)** instead of Smooth Tripod.
Only **one leg swings at a time**, order RR -> LF -> RM -> LR -> RF -> LM
(alternating sides). At any step, at most **1 leg per side is in the air
= 3 motors moving fast on that side**; the other side has 0 fast-moving
motors. The other 5 legs stay planted and creep backward slowly, ~7 mm
per step, so their power is low, not zero.
- 24 steps/cycle, 6 swing / 18 stance, lift 50 mm. Swing +127 mm,
  stance -127 mm, net 0/cycle. Host-tested: max 1 swinging leg per side,
  max lift 50 mm, max foot move 31 mm/step.
- Trade-off: slower, ~24 mm/s at full stick. Smooth Tripod (1) and your
  Pair push (6) are still there - press SELECT to cycle.
- Supervisor, every 6 steps: every leg's last commanded coxa/femur/tibia
  angles are checked. If a leg is within 5 deg of its mechanical limit,
  jumped more than 30 deg since the last check, or the IK solver flagged
  an unreachable foot, that leg is "too far": walk stops, serial prints
  `LEG ERR leg N`, web page shows it, and it clears when you let go of
  the stick. Honest note: true PID is not possible here - MG90S servos
  have no position feedback, so this is a commanded-position watchdog.
- Your try_three changes are kept: Pair push gait, ArduinoOTA,
  FEMUR_FLIP, WAVE_REVERSE, OTA env + partitions in platformio.ini.

## Smooth-tripod fix (this version) - why the old code slipped in place

The stock Phoenix gait was the problem, not your servos or floor:
1. **Drag during swing:** lift was a 3-level square wave and the foot moved
   horizontally in every lifted step, while still low. The tip dragged.
2. **Stance/swing mismatch:** Tripod 8 moved stance feet 5 x Travel/4 =
   1.25xTravel per cycle but swing only 1.0xTravel; Ripple 12 was 1.125x.
   That 12-25% surplus creeps the feet outward every cycle, legs splay.
3. **Ripple 12 default:** lifts one leg at a time, 5 planted feet fight
   each other while the body is dragged forward.
4. **Too low + too short a stride:** body at y=0 (feet only 25 mm below
   it, legs almost flat, almost no downward force) and travel halved, so a
   full stick gave ~63 mm stride, ~8 mm per stance step - less than
   backlash/slip. It shuffled in place.
5. **Too fast:** ~172 ms/step at full stick, servos never reached full
   lift before the next step.

What changed (only `src/Phoenix_Code.h` and `src/Phoenix_Input_Web.h`):
- New `GaitSmoothTripod()` in `Phoenix_Code.h`, used only for GaitType 1
  (Tripod 8, now the default). Two tripods A=RR+RF+LM, B=RM+LR+LF,
  offset half a cycle; 3 legs always planted. 12 steps/cycle, swing 42%.
  Swing: lift = 60 mm * sin(pi*t), horizontal = smoothstep(t) from
  -Travel/2 to +Travel/2, so horizontal speed is 0 at liftoff/touchdown
  and max mid-swing when the foot is highest. Stance: linear
  +Travel/2 to -Travel/2. Swing = +Travel exactly, stance = -Travel
  exactly, net 0/cycle, no creep. Verified in a host test of the exact
  C++ function: swing +100, stance -100, net 0, 3-6 legs in stance.
  Other gaits are untouched - press SELECT to cycle to them as fallback.
- Defaults: gait Tripod 8, lift 60 mm (was 50), body height 40 (was 0,
  legs now much more vertical, feet grip), Double Travel ON (full
  ~127 mm stride), step time ~240 ms at full stick (was ~172 ms,
  NomGaitSpeed 90 + SpeedControl 150). Speed up with PAD_RIGHT.
- TRIANGLE ("Body up/down") now toggles 40 -> 0 -> 40; R1 still toggles
  lift 60/80 mm; R2 still toggles Double Travel.

How to test: lift the robot, Power on, check it stands taller than
before. Put it on a rough floor (not smooth tile), push the left stick
fully forward and hold it - it should walk steadily, ~40 mm/s, feet
lifting cleanly with no dragging sound. If it still slips, try R1
(80 mm lift) and a rougher surface / rubber feet first - those are the
two biggest remaining physical factors.

## Web cal mode (no serial needed) - horn fitting, one servo at a time

Changed: `src/Phoenix_Driver_PCA9685.h`, `src/Phoenix_Input_Web.h`,
`src/index_html.h`. Serial `cal` / `e <pin>` / `off` / `exit` still work
exactly as before.

On the web page (http://192.168.4.1), tap **Calibration**:
1. Robot held in the AIR, legs free. Tap **Enter cal mode** - this turns
   the robot off and switches ALL servos off.
2. Tap one servo, e.g. **RR Coxa 0** - that servo alone holds at centre
   (1500 us + trim). Fit its horn, tighten the screw. Or tap **Whole leg**
   to hold all 3 servos of one leg at centre.
3. Tap **All Off**, then the next servo. Repeat for all 18:
   RR 0/1/2, RM 4/5/6, RF 8/9/10, LR 16/17/18, LM 20/21/22, LF 24/25/26.
4. Tap **Exit cal mode**, then Power ON to check the stand.

Horn angles: Coxa - arm straight along the leg (0 deg). Femur / Tibia -
arm at 90 deg to the leg segment. See the diagram in the chat.

Difference from serial: on the web page, tapping a servo switches the
previous one off first (one-at-a-time). Serial `e <pin>` leaves the
previous servo on until you type `off`.

The page shows "Cal mode: ON - holding: RR Coxa (pin 0)" etc. Power
cannot be turned on while cal mode is on. Closing the page lets go of
the held servo (All Off).

WebSocket protocol (new, `C` messages): `C1` enter, `C0` exit, `CO`
all off, `CE <pin>` one servo, `CL <leg>` one leg. Status JSON now
also sends `"cal"`, `"cp"` (active pin, -1 = none) and `"cl"`
(active leg, -1 = none).

## Auto walk test (no stick needed) - is it the code or the input?

A mode button tapped earlier (Translate / Rotate / Single leg) used to
stay on silently, and then the left stick no longer walked at all - it
just shifted/tilted the body, which looks like shuffling in place.
"Right stick walks" (R3) did the same for the left stick.

Two fixes in this version:
- Power ON always starts in Walk mode, Tripod 8, no right-stick-walk,
  no balance, no single leg selected.
- New **Auto walk test** button on the web page. Power ON, put the
  robot on turf, tap **Auto walk test** - it walks forward on its own
  for 10 seconds, full stick, no turn, no strafe, height 40, lift 60,
  Tripod 8. No stick, no mode buttons involved. STOP auto walk, or
  moving any stick, stops it.
  - If it walks forward in auto mode, the gait/code is fine and the
    problem was the stick / mode. Use the stick after that, in Walk mode.
  - If it still shuffles / turns in place in auto mode, the gait/IK
    is the problem, not the input - report that and the next fix is
    in the gait itself.

WebSocket protocol (new, `A` messages): `A1` start auto walk (10 s),
`A0` stop. Status JSON now also sends `"aw"` (1 = auto walking).
