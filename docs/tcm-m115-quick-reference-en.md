# TCM-M115 temperature controller: quick reference

The manufacturer's manual for the Yexian TCM controller exists only in
Chinese. This page collects, in English, the parts that IncuTEC needs, with
the manual section each statement comes from. Sources:

- [TCM user manual, 2021 edition (Chinese)](tcm-user-manual-zh.pdf)
- [Standard TCM data sheet, May 2021 (Chinese)](tcm-standard-datasheet-zh.pdf)
- [TCM-M115 engineering change notice, February 2022 (Chinese)](tcm-m115-engineering-change-notice-2022-02-zh.pdf)
- [Power supply selection note (Chinese)](tcm-power-supply-selection-zh.pdf)

It was compiled in November 2026 from the Chinese text and has not yet been
checked against the controller in the instrument. Where the display shows
something else, trust the display and correct this page.

## Ratings (data sheet)

| Item | TCM-M115 |
| --- | --- |
| Supply voltage | 5–24 V nominal, 4.7–25 V absolute limits. A higher voltage, or plugging in the supply cable while it is live, can destroy the module. |
| Output | Smoothed DC voltage of either polarity, up to 80 % of the supply voltage |
| Output current | Up to 15 A with a supply of 8 V or more |
| Sensor | NTC 10 kΩ (B = 3950) as supplied; other types can be selected |
| Cooling | Needs help at high current, see "Cooling the module" |

Both output terminals carry a voltage. Neither `TEC+` nor `TEC−` may touch
ground, and a mains-powered meter or oscilloscope must not be connected
across them. Use a battery-powered multimeter.

## Connectors (manual 2.2)

| Label | Function |
| --- | --- |
| F1 | Power terminals: `VIN+` and `GND` (supply), `TEC+` and `TEC−` (output to the Peltier modules) |
| F2 | Temperature sensor, 3-pin KF2510 |
| F3 | Remote connector, 2 × 4 pins at 2 mm pitch (PHD 2.0) |
| F4 | LEDs. `PWR`: powered. `ERR`: on = error, flashing = only a temperature-window error. `SW`: on = output active, flashing = switched on but no output, for example after an error |
| F5 | Latching push button for output on/off |
| F6 | RS-232 to a computer, 3-pin PH 2.0. True RS-232 levels, not TTL |
| F8 | RS-232 to the UIM display, 5-pin PH 2.0 |

The controller has **no fan output**. Its only power output is
`TEC+`/`TEC−`.

### Remote connector F3 (data sheet)

Pins 1, 3, 5, 7 form one row and 2, 4, 6, 8 the other. A dot marks pin 1.

| Pin | Name | Function |
| --- | --- | --- |
| 1 | `V+` | Small auxiliary supply, 4.5–12 V, 30 mA at most |
| 2 | `TC1SW` | Output on/off input. High is 2–5 V, low is below 0.8 V |
| 3 | `TC1LED−` | Cathode side of an external "output on" LED, 10 mA at most |
| 4 | `GND` | Signal ground, 100 mA at most. Not a power return |
| 5 | `ERRLED−` | Cathode side of an external error LED |
| 6 | `TC1TOK` | "Temperature inside window" status output, see below |
| 7 | — | Unused up to hardware V8.0. `ExtLock` input from V8.10 |
| 8 | `GND` | Signal ground |

The remote switch input works together with the push button F5 (manual
5.12). With the button in the on position, leaving `TC1SW` open switches the
output on and connecting it to `GND` switches it off. With the button in the
off position, connecting `TC1SW` to `V+` switches the output on.

## Menus on the UIM

Paths are as printed in the 2021 manual. Hardware version V8.10 (from
February 2022) rearranged the built-in menu, so a newer controller may show
the same parameters in other places; the parameter names remain. Save a
changed value, otherwise it is lost at the next power-up (manual 5.2).

| Function | Path on the UIM | Manual |
| --- | --- | --- |
| Target temperature, the value the user sets | `TC1 PV > Adjust Temp`, or `TC1 SV` | 5.5 |
| Internal setpoint, which moves towards the target at the ramp rate | `TC1 PV > Set Temp` | 5.5 |
| Ramp rate | `TC1 PV > Set Temp > Ramp Speed` | 5.5 |
| Lowest and highest allowed target | `TC1 PV > Set Temp > Min Set Temp`, `Max Set Temp` | 5.5 |
| Measured temperature | `TC1 PV > Actual Temp` | 5.5 |
| Sensor type | `TC1 PV > Temp Sensor > Temp Sensor` | 5.3 |
| Sensor offset correction | `TC1 Menu > Temp Sensor Menu > Sensor Offset` | 8.8 |
| Sensor-fault window, which switches the output off | `TC1 > RtOCP Flag > RtOCP`, `RtOCP LT`, `RtOCP HT` | 5.4 |
| Maximum output voltage | `TC1 PV > Output > Max V` | 5.6 |
| Measured output voltage | `TC1 PV > Output > Actual Vol` | 5.6 |
| Over-voltage threshold: setting, and value in effect | `TC1 PV > OVE Flag > Adj OVPV`, `OVPV` | 5.7 |
| Over-current threshold: setting, and value in effect | `TC1 PV > OCE Flag > Adj OCPC`, `OCPC` | 5.8 |
| Output mode: heating, cooling or both | `TC1 PV > Output > Mode` | 5.10 |
| Output on/off | `TC1 PV > Switch`, or `TC1 SW` | 5.12 |
| PID values | `TC1 Menu > PID Menu > Param P`, `Param Ti`, `Param Td`, `Interval` | 5.11, 9.4 |
| PID method, including auto-tuning | `TC1 Menu > PID Menu > PID Cal` | 9.3, 9.5 |
| Temperature window for the alarm and the status output | `TC1 Menu > OTE Flag > OTP`, `OTP Mode`, `OTP LT`, `OTP HT`, `OTP Hys` | 11.2 |
| Automatic recovery after an error | `TC1 Menu > AR Count > AR`, `AR Max`, `AR Delay` | 11.3 |
| Error log and current error status | `TC1 Menu > AR Count > Error Log`, `Error Status` | 6.4, 6.5 |
| Temperature of the controller board | `PCB > Actual Temp` | 4.6 |

## Rules that are easy to trip over

- The maximum output voltage, the over-voltage and over-current thresholds
  and the output mode can only be changed while the output is **off**
  (manual 5.6 to 5.10).
- The maximum output voltage cannot be set above the over-voltage threshold.
  If it refuses to go up, raise the threshold first (5.6).
- The over-voltage threshold must stay below 95 % of the supply voltage and
  below the maximum voltage of the Peltier modules (5.7).
- Over-voltage and over-current errors latch: the display keeps showing the
  error until the controller is power-cycled. Neither protection can be
  disabled (5.7, 5.8).
- The factory default for the maximum output voltage is 1 V (FAQ).
- While the output is off, the internal setpoint follows the measured
  temperature, so switching on starts a ramp from where the chamber is (5.5).
- Three events switch the output off: over-voltage, over-current and a
  dangerous board temperature (5.13). A reading outside the sensor-fault
  window (`RtOCP`) also switches it off (5.4). A reading outside the alarm
  window (`OTP`) is only reported.

## Two temperature windows with different jobs

**Sensor-fault window, `RtOCP` (manual 5.4).** If the measured temperature
leaves the window from `RtOCP LT` to `RtOCP HT`, the controller assumes a
broken or disconnected sensor and switches the output off. The manual
suggests using it as a general safety cut-out as well, for example against a
failed fan. For IncuTEC this is the over-temperature cut-out: a window of
about 5 °C to 45 °C contains every normal state and stops the heating if the
chamber runs away or the sensor falls off.

**Alarm window, `OTP`, and the status output `TC1TOK` (manual 10.2, 11.2).**
Inside the window `TC1TOK` is high. Outside it the signal goes low, the
`ERR` LED flashes and the display shows a message; the output stays on.

| `OTP Mode` | Window |
| --- | --- |
| `Position` | From `OTP LT` to `OTP HT`, as absolute temperatures |
| `Range` | From target − `OTP LT` to target + `OTP HT` |
| `LP & HR` | From `OTP LT` (absolute) to target + `OTP HT` |
| `LR & HP` | From target − `OTP LT` to `OTP HT` (absolute) |

`OTP Hys` adds hysteresis. Electrically the signal depends on the hardware
version. Up to V8.0 it is a push-pull output of 2–3.3 V with up to 1.5 kΩ
source resistance, which must not be pulled to a higher voltage. From V8.10
it is an open-drain output without pull-up (a solder bridge `TOK_PU` adds
1 kΩ to 5 V) and its polarity can be chosen. The signal can tell another
circuit that the chamber has reached temperature, for example to switch the
fans from fast to quiet.

## Suggested settings on a 24 V supply (manual 14.2)

The closest case in the manufacturer's table to the Laird assembly is two
15 V modules in series on a 24 V supply: maximum output voltage 20 V,
over-voltage threshold 21–22 V, over-current threshold 8 A. The table
describes operation at the controller's limit and asks for extra cooling of
the module in that case. The power supply note adds: choose a supply of at
least 1.2 times the Peltier power, use 24 V when the Peltier needs more than
10 V, and give the controller its own leads to the supply.

## Auto-tuning (manual 9.5)

Auto-tuning measures the system; it does not regulate. Set everything else
first (supply, maximum output voltage, output mode, protections). Then, with
the output off, choose auto-tuning under `PID Cal` and switch the output on.
The controller drives at full output so that the temperature swings around
the target, calculates P, Ti, Td and the interval, and switches itself off.
Check that `PID Cal` is back on the normal (positional) method, test the
result and save it, or the previous values return at the next power-up. The
factory values are P 0.4, Ti 40, Td 0.1 and interval 100 ms. The result is
optimised for the target temperature used during the run.

## Cooling the module (manual 4.1, 4.6; data sheet)

The controller measures its own board temperature (`PCB > Actual Temp`). It
starts to reduce the output current at a board temperature of 55–60 °C and
switches the output off at
the dangerous-temperature threshold (75 °C in the manual's example, with
10 °C of hysteresis). The data sheet gives the current the module can carry
for a temperature rise below 30 °C:

| Mounting | Share of the 15 A maximum |
| --- | --- |
| Lying on a wooden table | 50 % |
| Free in air, or on a small metal plate | 70 % |
| On a large heat sink, a metal enclosure or a metal bench, or with forced air | 100 % |

IncuTEC needs 6–7 A, below the 50 % figure, but that figure is for open air
and the controller sits in a closed printed box. Read the board temperature
after an hour at full output.

## Hardware revision V8.10 (change notice of 21 February 2022)

Controllers built after this date differ from the 2021 manual in these
points: `TC1TOK` is open-drain with selectable polarity; pin 7 of the remote
connector is an `ExtLock` input; the built-in menu is arranged differently;
Modbus was added; the automatic-recovery settings were merged (0 = never,
255 = always). Which version is installed has not been recorded yet; the
system information menu (manual 11.5) is the place to look.
