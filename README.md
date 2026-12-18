# Solar Elevation Tracking with ESP32

This project uses a u-blox NEO-M8N GPS receiver to calculate the Sun’s elevation and drive a geared NEMA23 stepper motor through a DM542 V3. The ESP32 reports solar position about once a minute and schedules a new motor correction **420 seconds after each completed move**.

The firmware supports **one motor and one selected axis per boot**. Use `elevation-reference` for elevation. The separate `tracker-reference` command selects azimuth on the same pins. Stop and restart the ESP32 to change axes.

**Bench setup:** The motor is unloaded. Position is estimated from completed RMT pulses. There is no encoder, automatic homing, or physical limit feedback. This guide assumes a pointer driven directly by the gearbox output.

## Quick start after calibration

Wait for a fresh GPS fix during the **06:00–18:00 IST** operating window. Measure the pointer’s actual elevation above horizontal. If it is at **30°**, enter this single command at the `CSP>` prompt.

```text
elevation-reference 30 CONFIRM_PHYSICAL_REFERENCE
```

**This command can start physical movement immediately.** Replace `30` with the actual angle. Horizontal is 0° and straight up is 90°. For example, if the pointer is at 30° and solar elevation is 45°, the first move raises it by approximately 15°. Later corrections can move it up or down.

The ESP32 starts disarmed after every reset. It remembers the confirmed direction in non-volatile storage (NVS). It requires a new physical reference each boot. For a first installation or a change in wiring, follow [First-time direction calibration](#first-time-direction-calibration).

## Hardware and wiring

The bench uses an ESP32-WROVER-IE, NEO-M8N with antenna, DM542 V3 in **5 V signal mode**, NEMA23 motor with a 25:1 worm gearbox, two BC337 transistors, two 1 kΩ resistors, two 10 kΩ resistors, a regulated 5 V signal supply and a 24 V / 5 A motor supply.

Switch off power before changing wiring. Check the BC337 lead order against the datasheet for the actual parts. Keep the gearbox output clear during operation.

### GPS and serial console

| From | To |
|---|---|
| GPS TX | ESP32 GPIO25, UART2 RX |
| GPS RX | ESP32 GPIO26, UART2 TX |
| GPS GND | ESP32 GND |
| GPS VCC | Supply rated for the specific GPS breakout board |
| GPS antenna | Receiver antenna connector |
| ESP32 development board USB serial port | Computer running ESP-IDF Monitor, UART0 |

GPS uses UART2 at **9600 baud**. The `CSP>` commands use UART0. Verify that GPS UART levels are compatible with 3.3 V ESP32 pins.

### STEP and DIR interface

The two BC337 stages pull the negative driver inputs low when the corresponding ESP32 output is high. The ESP32 and the 5 V signal supply share a ground.

| Connection | STEP channel, Q1 | DIR channel, Q2 |
|---|---|---|
| ESP32 output to transistor base | GPIO18 through 1 kΩ | GPIO19 through 1 kΩ |
| Base to emitter | 10 kΩ | 10 kΩ |
| Emitter | Common signal GND | Common signal GND |
| Collector | DM542 PUL− | DM542 DIR− |
| Driver positive input | PUL+ to regulated +5 V | DIR+ to regulated +5 V |

Connect the 5 V supply negative to ESP32 GND and both emitters. Keep the transistor interfaces between GPIO18/GPIO19 and the driver. Do not connect 5 V directly to an ESP32 GPIO.

### Driver power and motor phases

| DM542 terminal | Connection |
|---|---|
| DC+ / V+ | +24 V motor supply |
| DC− / GND | 24 V motor supply return |
| A+ and A− | Both ends of motor winding A |
| B+ and B− | Both ends of motor winding B |
| ENA+ and ENA− | Both disconnected, driver default enabled |

Identify winding pairs from the motor documentation or by continuity with the motor disconnected and unpowered. Wire colours vary. Never unplug motor leads while the driver is powered. The 24 V supply is for the driver only.

**Software stop does not remove motor power.** The driver can hold torque with ENA open. A software command cannot replace an independent hardware stop.

### Motor settings

| Parameter | Bench configuration |
|---|---|
| Motor step angle | 1.8°, 200 full steps per revolution |
| Microstepping | 2, giving 400 pulses per motor revolution |
| Gearbox | 25:1, giving 10,000 pulses per output revolution |
| Nominal output increment | 0.036° per pulse |
| Reported DM542 DIP positions | SW1–SW8 in order: ON, ON, OFF, OFF, OFF, ON, ON, ON |
| Reported driver current | 2.84 A peak / 2.03 A RMS |
| Default maximum speed and acceleration | 80 pulses/s and 80 pulses/s² |
| STEP high time / DIR setup / DIR hold | 5 µs / 10 µs / 10 µs at the ESP32 |
| Elevation software range | 0° to 90° above horizontal |
| Maximum scheduled correction | 10° after initial alignment |

Check the DIP table on your exact driver revision and the motor phase-current rating before powering up. The supply’s 5 A rating is not the motor phase-current setting. The software range assumes the unloaded output can travel freely across that range.

## Build and open the console

Use an ESP-IDF **v5.5.3** terminal in the project root. The target is classic ESP32. Replace `COM4` with your board’s serial port.

```bash
idf.py build
idf.py -p COM4 flash monitor
```

Wait for `CSP>`. Enter one command at a time and wait for its result. A queued request only confirms receipt. Startup may mention azimuth defaults until you select elevation.

## First-time direction calibration

1. **Check readiness.** Confirm the motor is disarmed and GPS shows a fresh, valid fix. If wiring or orientation changed, run `elevation-direction-clear` while disarmed **before entering a reference**. Otherwise a stored calibration could start motion.

   ```text
   tracker-status
   ```

2. **Select elevation and enter the measured angle.** This example assumes the pointer is 30° above horizontal. Without saved elevation calibration, the motor arms for an unloaded jog only. Wait for the elevation selection and jog-only messages.

   ```text
   elevation-reference 30 CONFIRM_PHYSICAL_REFERENCE
   ```

3. **Check upward movement.** Leave room for the jog. Watch the output pointer and wait for `Bounded jog completed`.

   ```text
   tracker-jog 1 CONFIRM_UNLOADED_JOG
   ```

   A +1° request rounds to 28 pulses, approximately +1.008°. If the pointer moves down, stalls or cannot be seen clearly, enter `tracker-stop` and investigate before confirming. RMT completion alone cannot establish direction.

4. **Save the observed direction.** Only confirm if the positive jog raised the pointer. Wait for `Direction saved in NVS`. Elevation and azimuth have separate calibration records.

   ```text
   tracker-direction-confirm CONFIRM_DIRECTION_MAPPING
   ```

5. **Preview the target.** The estimated angle already includes the jog. Do not enter the original reference again.

   ```text
   tracker-preview
   ```

6. **Start the first tracking session.** This can move the motor through the full initial alignment. On later boots, use the [single reference command](#quick-start-after-calibration).

   ```text
   tracker-track-start
   ```

## Command reference

| Serial Monitor command | When to use it |
|---|---|
| `help` | List registered console commands. |
| `tracker-status` | Check the selected axis, GPS freshness, motor state, calibration and completed pulse count. |
| `elevation-reference 30 CONFIRM_PHYSICAL_REFERENCE` | Select elevation and supply the actual angle. With saved calibration this arms and starts tracking. |
| `tracker-jog 1 CONFIRM_UNLOADED_JOG` | Check upward motion while armed and tracking disabled. Use `-1` for downward motion. The maximum magnitude is 1°. |
| `tracker-direction-confirm CONFIRM_DIRECTION_MAPPING` | Save the selected axis direction after a correctly observed test jog. |
| `tracker-preview` | Inspect the solar target and estimated movement without sending a new move. Preview does not pause active tracking. |
| `tracker-track-start` | Begin tracking after the first calibration or a manual re-arm. Requires a valid reference and confirmed direction. |
| `tracker-stop` | Cancel tracking and disarm. The active finite RMT chunk may finish first. |
| `tracker-disarm` | Request the same software stop and disarm. |
| `tracker-arm` | Re-arm after a stop only if the reference is still valid and the motor is idle. Skip this if already armed. |
| `elevation-direction-clear` | Forget elevation calibration while disarmed, before selecting an axis or while elevation is selected. Repeat calibration afterward. |
| `tracker-direction-clear` | Clear the current axis calibration and reference while disarmed. Before axis selection this affects azimuth. |
| `tracker-fault-clear CONFIRM_FAULT_CAUSE_INSPECTED` | After stopping and correcting the fault cause, clear the fault. Confirm a fresh physical reference before resuming. |
| `tracker-reference 180 CONFIRM_PHYSICAL_REFERENCE` | Azimuth only. On a separate boot, use the actual azimuth angle. This can start azimuth movement. |

### Optional bench configuration

Use this advanced command only while idle and disarmed. For elevation, first select elevation and then use `tracker-stop`. Running this command before selecting an axis assigns the motor to azimuth for that boot.

```text
tracker-bench-enter <physical_ref_deg> ENA_UNCONNECTED <max_hz> <accel_pulses_s2> <min_deg> <max_deg> <max_correction_deg> <positive_dir_level>
```

Replace every placeholder. The final argument is GPIO19’s level for increasing elevation, either `0` or `1`. For example, if the positive jog went down, stop, check the current level with `tracker-status`, measure the actual angle again, and use the opposite level. Keep elevation limits within 0–90°. The command leaves the motor disarmed. Use `tracker-arm`, repeat the unloaded jog, and confirm only after observing the correct direction. Speed and travel overrides apply to this boot only.

## How tracking and recovery work

The scheduler uses a fresh GPS position and UTC timestamp to calculate solar elevation. It subtracts the estimated gearbox angle from the target. Positive errors raise the pointer and negative errors lower it after calibration.

```text
signed pulses = round((solar elevation − estimated elevation) × 10000 / 360)
```

The controller splits larger moves into bounded segments. It updates the estimate from completed RMT transmissions. For example, a +15° alignment requests 417 pulses, equivalent to +15.012° of commanded rotation. Backlash, missed steps and mechanical slip can change the real output angle.

- **No motion after reference:** Check `tracker-status` for the selected axis, direction confirmation, fresh GPS and motor faults. Tracking requires the Sun above the horizon and a time from 06:00 up to, but excluding, 18:00 IST.
- **GPS loss or end of window:** Tracking stops and disarms. Wait for valid conditions. If the reference is still valid and the shaft has stayed in place, use `tracker-arm` followed by `tracker-track-start`. Otherwise measure and enter a new elevation reference.
- **Interrupted move or fault:** Wait for the motor worker to become idle. Inspect the mechanism and driver. Clear a latched fault only after correcting its cause. A new reference can start motion immediately with saved calibration.
- **Small or invisible corrections:** Compare the RMT count and watch a marked pointer against a fixed angular scale. The reported angle is an open-loop estimate.

## Source files

| File | Purpose |
|---|---|
| [elevation_tracker.c](main/elevation_tracker.c) | Elevation target, calibration namespace, reference handling and upper limit |
| [tracker_axis.h](main/tracker_axis.h) | Shared axis interface |
| [azimuth_tracker.c](main/azimuth_tracker.c) | Shared scheduler, motion planning, position estimates and azimuth selection |
| [motor_control.c](main/motor_control.c) | FreeRTOS motor worker, RMT STEP pulses and DIR control |
| [tracker_console.c](main/tracker_console.c) | Serial commands and command queue |
| [gps.c](main/gps.c) | UART2 reception, GPS validation and recovery |
| [solar_calc.c](main/solar_calc.c) | Solar position calculations |
| [main.c](main/main.c) | Startup, GPS reports and tracker processing |
