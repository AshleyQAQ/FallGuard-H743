# FallGuard H743 prototype

Firmware prototype for an STM32H743IIT6 board, LSM6DSOX IMU and MAX30102
optical sensor. Both sensors have been probed on the H743 board; the fall
detector and oxygen estimate are not clinically validated.

## Current behavior

- Runs from the internal HSI clock at 64 MHz; APB1 and the I2C1 kernel clock are 16 MHz.
- Toggles the board's presumed PC13 status LED at a rate set by alarm state.
- Serial logging is disabled by default because no USB-to-TTL adapter is
  available. For SWD debugging, add `g_fg_debug` to the CubeIDE Expressions
  view. Set `FG_ENABLE_UART_LOG` to 1 in `Core/Inc/fallguard_config.h` later
  to use USART2 on PA2/PA3 at 115200 baud with a **3.3 V TTL** adapter.
- Uses I2C1 on PB8/PB9 at approximately 100 kHz, with timing taken from
  STM32H743 reference manual RM0433, Table 379 (16 MHz kernel clock).
- Probes LSM6DSOX at 7-bit addresses 0x6A and 0x6B. If found, configures
  acceleration at +/-8 g, gyro at +/-500 dps, both at 104 Hz.
- Probes MAX30102 independently at 7-bit address 0x57. If its part ID is 0x15,
  configures red/IR mode at 100 samples/s and drains its 32-sample FIFO every
  20 ms. FIFO overflows and I2C errors are visible in `g_fg_debug`.
- `ppg_processor.c` estimates pulse rate from the infrared waveform and
  suppresses peak detection while the IMU reports marked motion. Inspect
  `ppg_red_raw`, `ppg_ir_raw`, `ppg_ir_filtered`, `heart_rate_bpm`, and
  `heart_rate_valid` in the debugger. These values are experimental.
- `spo2_processor.c` computes a 4-second red/IR AC-to-DC ratio, updated once
  per second. `spo2_signal_valid` reports optical waveform quality, while
  `spo2_estimate_percent` is an **uncalibrated demonstration estimate**, not a
  medical SpO2 measurement. It is cleared on motion, loss of signal, or stale
  samples. Do not use the estimate for health or alarm decisions. Calibrate
  the specific optics against an appropriate reference and validate across
  users and conditions before claiming SpO2 accuracy.
- Updates `g_fg_debug` with the current state, probe count, WHO_AM_I, I2C error,
  sample count and raw six-axis readings. With no IMU connected, `state` should
  remain `FG_IMU_WAITING` (2) and `probe_attempts` should increment once per
  second. After connection, `state` should become `FG_IMU_READY` (3) and
  `sample_count` should increase. The expected WHO_AM_I is `0x6C`.
- When serial logging is enabled, logs one of every four accepted samples as
  raw integer CSV. Wireless alarms are not implemented yet.

## Fall-event prototype

The independent `fall_detector.c` module tracks a low-acceleration interval,
a subsequent impact within 1.5 s, and 0.6 s of low motion within a maximum
5 s post-impact window. On impact, `fall_phase` becomes 2 immediately and the
LED starts its fast prealert pattern. After the low-motion check it enters a
15 s cancellation window before latching an alarm. The constants in
`fall_detector.h` are preliminary and require recordings from the actual wrist.
This is not a validated fall detector or emergency service.

`g_fg_debug.fall_phase` is 0=monitoring, 1=low acceleration, 2=impact,
3=confirmation, 4=alarm. The PC13 pin toggles every 500 ms in normal operation,
100 ms after impact, 250 ms during confirmation and 100 ms during alarm. To exercise the state
machine over SWD before a screen or button is attached, write `1` to
`g_fg_debug.command` to cancel during confirmation, or `2` to acknowledge a
latched alarm. This debug command is not a user control.

`g_imu_trace` and `g_ppg_trace` are 512-entry RAM ring buffers for SWD waveform
inspection. `g_trace_state` records each write index and valid count. After a
fall candidate is confirmed, recording continues for 3 seconds then freezes,
preserving samples from before and after the event. Write `3` to
`g_fg_debug.command` to clear the counts and resume recording. The arrays are
ordered circularly: the oldest valid entry is at `(write_index - count + 512)
% 512`. Resetting the capture does not zero old array contents; use the counts.

When a fall candidate reaches confirmation, `alert_time_ms`,
`alert_heart_rate_bpm`, `alert_heart_rate_valid`, and `alert_ppg_ir_raw` retain
the PPG context at that moment. A missing or poor PPG reading does not suppress
the fall alert.

The user's TJC 1060X570-family display will be used after its full model
suffix, power requirements and interface mode are confirmed. It uses a UART
to communicate with the H743; a USB-to-TTL debugging adapter is unnecessary.

## Opening and building

Import this folder into STM32CubeIDE as an existing project. The `.project`
and `.cproject` files target the STM32H743IIT6. A standalone `Makefile` is also
provided and uses the Arm GCC 12.3 toolchain installed with this computer's
STM32CubeIDE under `D:/STM32CubeIDE_1.8.0`.

`FallGuard_H743.ioc` shows the current pin map in CubeMX: PB8=I2C1_SCL,
PB9=I2C1_SDA, PA13/PA14=SWD and PC13=status output. The firmware was written
with manual HAL initialization in `Core/Src/board.c`; changing the `.ioc` alone
will not change the compiled firmware. Do not use CubeMX Generate Code on this
project without first migrating the handwritten initialization, because it
could overwrite or conflict with the working sources. If the `.ioc` is not
visible immediately in Project Explorer, select the project and press F5.

Build from PowerShell:

```powershell
& 'D:\STM32CubeIDE_1.8.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.1.300.202402091052\tools\bin\make.exe' -C '<local-project>
```

No automatic flashing is performed. Verify the board, pinout, power and SWD
connection before loading firmware.

Run the portable detector tests with a native GCC installation:

```powershell
gcc -std=c11 -Wall -Wextra -Werror -I Core/Inc Core/Src/fall_detector.c tests/test_fall_detector.c -o tests/test_fall_detector.exe
.\tests\test_fall_detector.exe
gcc -std=c11 -Wall -Wextra -Werror -I Core/Inc Core/Src/ppg_processor.c tests/test_ppg_processor.c -lm -o tests/test_ppg_processor.exe
.\tests\test_ppg_processor.exe
gcc -std=c11 -Wall -Wextra -Werror -I tests/stubs -I Core/Inc Core/Src/max30102.c tests/test_max30102.c -o tests/test_max30102.exe
.\tests\test_max30102.exe
gcc -std=c11 -Wall -Wextra -Werror -I Core/Inc Core/Src/trace_capture.c tests/test_trace_capture.c -o tests/test_trace_capture.exe
.\tests\test_trace_capture.exe
```

## Debugging with the user's HSDAP

Use the HSDAP's labeled SWD pinout when connecting the target.
Connect target GND, SWDIO, SWCLK and target 3.3 V reference according to the
HSDAP's own pinout. The board must have a valid 3.3 V supply. Since HSDAP
typically uses CMSIS-DAP, its debug configuration may require an external
OpenOCD/GDB server rather than CubeIDE's default ST-LINK launch settings.
Do not choose ST-LINK in CubeIDE merely because this is an STM32 target.

The connected HSDAP has since been confirmed with the bundled OpenOCD as a
CMSIS-DAP probe; OpenOCD identified the STM32H7 Cortex-M7 over SWD. CubeIDE's
auto-created `FallGuard_H743.launch` is an ST-LINK launch and will report
"No ST-LINK detected" with this probe. For a direct HSDAP route in PowerShell:

```powershell
cd <local-project>
.\tools\flash_hsdap.ps1 -ProbeOnly  # read-only connection check
.\tools\flash_hsdap.ps1             # flash the current Debug ELF and verify
.\tools\check_sensors_hsdap.ps1     # reset, run 5 s, read sensor status over SWD
.\tools\check_sensors_hsdap.ps1 -ImuOnly # show six-axis raw data without MAX30102
.\tools\check_sensors_hsdap.ps1 -ImuOnly -Seconds 1 # take a 1-second snapshot
.\tools\check_sensors_hsdap.ps1 -PpgOnly -Seconds 15 # MAX30102 and prototype oxygen estimate
```

The second command overwrites the target's current firmware. The script uses
the OpenOCD installation bundled with this PC's STM32CubeIDE. It is not an
STM32CubeIDE Debug launch; the IDE's bug icon still needs a CMSIS-DAP/GDB
configuration before the Expressions view can inspect `g_fg_debug`.
The status script works without an IDE debug launch and does not flash; it
reports the IMU and MAX30102 IDs, sample counts, and I2C error code. Its default
2-second wait is solely for a snapshot after resetting the board; firmware
sampling and fall detection run continuously at the IMU's 104 Hz output rate.

Once attached and running, pause the core and add `g_fg_debug` in the
Expressions view. `uptime_ms` and `probe_attempts` allow a basic SWD-only
check before the sensor arrives; the raw arrays become useful after wiring it.

## Origin of third-party files

ST's H7 HAL and CMSIS files were copied from the user's existing local H743
project (`<local-project>`) with their license files retained.
The LSM6DSOX register driver comes from the locally installed X-CUBE-MEMS1
11.0.0 package; its license is at `Core/Inc/LSM6DSOX_LICENSE.txt`.
