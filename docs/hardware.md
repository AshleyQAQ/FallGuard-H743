# Hardware review before first power-up

| H743 carrier board | LSM6DSOX breakout | Purpose |
|---|---|---|
| +3.3 V | VCC | Supply; confirm the purchased breakout accepts 3.3 V |
| GND | GND | Common ground |
| PB8 | SCL | I2C1 clock |
| PB9 | SDA | I2C1 data |

MAX30102 uses the same PB8/PB9 I2C bus and GND, at 7-bit address 0x57.
Check the exact purchased breakout's VCC rating and I2C pull-up voltage
before connecting it. The bare IC power requirements do not describe every
breakout's VCC pin. All MCU-facing SDA/SCL levels must be 3.3 V compatible.
Do not join a 5 V pull-up rail to the H743 I2C pins.

The firmware checks LSM6DSOX WHO_AM_I 0x6C and MAX30102 PART_ID 0x15.
Both sensors are optional at boot and are retried independently every second.

Do not wire by cable color. The four-pin connector order and the break-out's
CS and SDO/SA0 pull resistors must be verified from the actual module or seller
schematic. For I2C, CS must be high; SDO/SA0 selects address 0x6A or 0x6B.
The INT pins and 3VO pad are unused in this first build. External I2C pull-ups
may be needed if the breakout does not include them.

The H743 carrier photo labels a UART2 header, but its exact link to PA2/PA3
has not been continuity-tested. Do not connect its +5 V pin to a USB-TTL
adapter. The user has an HSDAP programmer for SWD. Check its exact mode and
pinout before flashing; a USB serial adapter is not needed.

The user's TJC 1060X570-family display is a 7-inch serial HMI for a bench
demonstration. Confirm its full model suffix, power requirements and interface
mode before wiring. Do not power it from the H743 board's 3.3 V pin. The final
wearable will need a smaller display or phone interface.

The PC13 LED polarity and pin connection are inferred from the board photo and
must be checked on hardware. The firmware toggles the pin, so either polarity
can show a heartbeat if the connection is correct.

## First hardware check

1. Power off, then verify module pin labels, power ratings, ground, and I2C
   pull-up voltage. Connect only one module at a time for the first probe.
2. With HSDAP/SWD running, watch `g_fg_debug`. For the IMU, `state=3`,
   `imu_who_am_i=0x6C`, and `sample_count` increasing indicate acquisition.
   For the PPG, `ppg_state=1`, `ppg_part_id=0x15`, and `ppg_sample_count`
   increasing indicate FIFO acquisition.
3. Put a finger over the MAX30102 optical window and inspect `ppg_red_raw`,
   `ppg_ir_raw`, `ppg_ir_filtered`, `ppg_signal_present`, and
   `heart_rate_valid`. These are engineering signals, not medical readings.
4. Move the IMU by hand and inspect `accel_mg`, `gyro_peak_dps`, and
   `fall_phase`. Do not test with a real fall. The detector thresholds are
   provisional until motion traces have been collected.
5. Inspect `g_imu_trace`, `g_ppg_trace` and `g_trace_state` in the debugger
   to review recent samples. A confirmed candidate freezes both buffers
   after 3 more seconds. Set `g_fg_debug.command=3` to resume capture.

MAX30102 register settings follow the
[Analog Devices data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf).
