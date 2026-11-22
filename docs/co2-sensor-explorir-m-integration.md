# CO₂ sensor upgrade: GSS ExplorIR-M-20

The Sensirion SCD30 that IncuTEC was built with measures up to 4 % CO₂ and is
only specified for accuracy up to 1 %. Mammalian cell culture needs 5 %, so
the CO₂ control now uses a GSS ExplorIR-M-20 (RS 180-9026), an NDIR sensor
with a 0–20 % range and a serial (UART) output.

**Status (November 2026):** the firmware in `control/Codes/SS3_1_eng_mod6/`
compiles for an Arduino Uno and passes a test against a simulated sensor. It
has not yet run on the real controller. The items marked *verify* below must
be checked on the hardware before the incubator is trusted with cells.

## What the sensor needs

The figures are from the GSS data sheet, revision 4.7
([copy in this repository](SensorDatasheets/gss-explorir-m-co2-sensor-datasheet.pdf)).

| Property | Value | What it means for IncuTEC |
| --- | --- | --- |
| Supply | 3.25–5.5 V, about 1 mA average, 35–40 mA short peaks | Powered from the Arduino's 5 V. No extra power supply. |
| Interface | UART, 9600 baud, 8N1, commands end with CR LF | Not I²C, so it cannot share the Grove I²C ports. It gets its own two digital pins. |
| Logic levels | Output high 2.6–3.0 V. Input high from 1.8 V, absolute maximum 5 V | A 5 V Arduino needs a level shifter on both data lines (see below). |
| Pins | 1 `Rx_In`, 2 `Tx_Out`, 3 `GND`, 4 `VDD` | Four thin solder pins about 4 mm long, not on a 2.54 mm grid and not a Grove plug. The sensor is wired to a small carrier board (see "Sensor carrier"). |
| Measures | CO₂ only | Temperature and humidity still come from the SCD30. |
| Accuracy | ±(70 ppm + 5 % of reading) | About ±0.25 % CO₂ at the 5 % setpoint, so validate against a reference. |
| Environment | 0–50 °C, 0–95 % RH non-condensing | Fine at 37 °C. Keep it away from condensation and droplets. |
| Output scaling | `Z` value × multiplier = ppm; multiplier 10 | `Z 05000` = 50 000 ppm = 5.00 %. The firmware reads the multiplier from the sensor. |

## The SCD30 stays

Keep the SCD30 on its I²C port. It still provides the chamber temperature and
relative humidity on the display and in the log, which the ExplorIR-M cannot.
Its CO₂ value is no longer used for control, but it is logged next to the
ExplorIR value, which gives a free plausibility check while the chamber fills
(both sensors should agree below about 3.5 %). The firmware also uses it as an
over-dose guard: if the SCD30 sits at its 4 % limit while the ExplorIR still
reads below 2 %, dosing stops and the display shows `CO2 MISMATCH!`.

## Parts to add

| Per incubator | Part | Notes |
| --- | --- | --- |
| 1 | Bidirectional logic level converter, 3.3 V ↔ 5 V, BSS138 type, 2 or 4 channels | For example SparkFun BOB-12009 or Adafruit 757; in Santiago, AFEL's "Conversor de nivel lógico I2C 5V a 3.3V" (4 channels). Only needed if the controller board runs on 5 V (see "Which board"). |
| 1 | Small piece of perfboard or stripboard | Carrier for the sensor. |
| 2 | Grove 4-pin cables | One is cut and soldered to the level shifter, one runs to the sensor. |
| 1 each | 100 nF ceramic and 10 µF capacitor | Across `VDD` and `GND` at the sensor. |
| 1 | Jumper wire | From the Arduino `3V3` header pin to the level shifter. |

The GSS evaluation kit and a USB-to-serial adapter are not needed: the sketch
`control/Codes/ExplorIR_test/` turns the Arduino into the test adapter.

## Which board is in the controller?

The repository does not record the microcontroller board, so *verify* it
before wiring. Read the name on the board and measure the voltage between
`IOREF` (or `5V`) and `GND` on its header.

An Arduino Uno or a Seeeduino set to 5 V has 5 V logic and needs the level
shifter (wiring A). A board that runs on 3.3 V connects directly (wiring B).
The firmware is written for an ATmega328P board (Uno class). On another
processor family the serial port setup has to be adapted.

## Wiring

The firmware expects the sensor on Grove port **D7**, which carries Arduino
pins D7 (yellow wire) and D8 (white wire). *Verify* that this port is free:
the system diagram and the code in this repository disagree about the port
assignment, and the code is taken as the reference here (switch on D2, relay
on D3, SD card on D4 and D10–D13).

### Wiring A: 5 V board, with level shifter

The level shifter sits in the controller box next to the Arduino. Only four
wires run to the sensor in the chamber.

| From | To |
| --- | --- |
| Grove D7 red (5 V) | Level shifter `HV`, and sensor pin 4 `VDD` |
| Grove D7 black (GND) | Level shifter `GND`, and sensor pin 3 `GND` |
| Arduino `3V3` header pin | Level shifter `LV` |
| Grove D7 yellow (D7, Arduino receives) | Level shifter `HV1`; `LV1` goes to sensor pin 2 `Tx_Out` |
| Grove D7 white (D8, Arduino transmits) | Level shifter `HV2`; `LV2` goes to sensor pin 1 `Rx_In` |

Transmit and receive are crossed: the sensor's output goes to the Arduino's
input. The sensor is powered from 5 V rather than 3.3 V because its minimum
supply is 3.25 V, which leaves no margin on a 3.3 V rail at the end of a cable.

### Wiring B: 3.3 V board, direct

Sensor pin 4 to 3.3 V or 5 V, pin 3 to GND, pin 2 `Tx_Out` to D7, pin 1
`Rx_In` to D8. No level shifter.

### Sensor carrier

The package drawing on page 5 of the data sheet shows the sensor from the
pin side. The body is a cylinder of 20 mm diameter and 18 mm height with
four pins about 4 mm long:

| Pin | Marking on the base | Position, seen from the pin side |
| --- | --- | --- |
| 2 `Tx_Out` | `TX-OUT` | 7 mm to one side of the centre line |
| 1 `Rx_In` | `RX-IN` | Same side, 2.0 mm from pin 2 |
| 3 `GND` | `0V` | 5 mm to the other side of the centre line, about level with pin 1 |
| 4 `VDD` | `VDD` | Same side as pin 3, about 5 mm from it |

Nothing sits on a 2.54 mm grid, so the sensor does not drop into perfboard,
and jumper sockets do not grip the thin pins. The practical carrier:

1. Solder four thin flexible wires, about 5 cm long, directly to the pins.
   Go by the markings moulded into the base next to the pins, not by wire
   colour. Solder quickly, the housing is plastic.
2. Insulate each joint with heat-shrink tubing. Pins 1 and 2 are only 2 mm
   apart.
3. Take the wires to a small piece of perfboard that carries the two
   capacitors (across `VDD` and `GND`) and the cable to the controller, and
   fix the sensor body to the board so that the pins carry no load.

For a first power-up, a bench supply set to 5 V with a 50 mA current limit is
a cheap insurance against a swapped supply pin. A new sensor then sends a
reading twice per second on `Tx_Out`, which idles near 3 V.

Mount the sensor where the chamber air circulates, at about sample height,
away from the CO₂ inlet, the humidifying water and cold walls where
condensation forms. Its top membrane must stay open to the air.

## Firmware

| Sketch | Purpose |
| --- | --- |
| `control/Codes/ExplorIR_test/` | Bench test. Prints readings every 2 s and passes typed commands to the sensor. Use it first. |
| `control/Codes/SS3_1_eng_mod6/` | Incubator controller. Replaces `SS3_1_eng_mod5`. |

Libraries: Grove RTC DS1307, Grove OLED Display 0.96" (`SeeedOLED`), Seeed
SCD30, SD, and SoftwareSerial (part of the Arduino AVR core).

What changed from mod5:

| Area | mod5 | mod6 |
| --- | --- | --- |
| CO₂ value used for control | SCD30 | ExplorIR-M, polled once per loop over SoftwareSerial |
| Setpoint | 2 % | 5 % (`co2set`) |
| Sensor failure | A missing or silent SCD30 reads as 0 % and the valve keeps dosing | No valid reading for 10 s closes the valve and shows `CO2 SENSOR FAULT`; the sensor is re-initialised automatically |
| Pressure | Not considered | Corrected to the local pressure (`pressureMbar`, default 950 mbar) |
| Auto-calibration | — | Auto-zero is switched off at every start |
| Hang protection | None | 8 s watchdog, I²C timeout |
| Display | Status line unused | Status line shows gas on/off and the setpoint |
| Log | 11 columns | Adds raw ExplorIR value, SCD30 CO₂, validity flag and pulse length |
| Memory | Dynamic `String` objects | Fixed buffers; 83 % of flash and 70 % of RAM on an Uno |

The dosing rule itself is unchanged: one pulse of `co2gastime` every
`co2period` loops while below the setpoint, shortened to a third within 10 %
of the setpoint. `co2periodFill` allows a shorter interval during the initial
fill; it is set equal to `co2period` until the fill behaviour at 5 % has been
measured. The unused anaerobic-chamber control code was removed from this
file and remains in `control/ReferencesCodes/`.

### Pressure correction

An NDIR sensor counts CO₂ molecules in its light path, so at the lower air
pressure of Santiago it under-reads the volume percentage by roughly 9 %.
Left uncorrected, a displayed 5.0 % would really be about 5.5 %. The firmware
applies the data sheet correction C₂ = C₁ / (1 + Y·(1013 − P)).

Below 1500 ppm, Y is the data sheet polynomial. Above 1500 ppm the firmware
uses the constant Y = −0.00135 per mbar. The sixth-order polynomial printed in
the data sheet gives −0.00131 to −0.00138 between 0.15 % and 3 % CO₂ but turns
positive near 5 % when evaluated in ppm, which cannot be right for a sensor
that goes to 20 %; the GSS pressure application note quotes a constant of
about −0.0014 for high concentrations. The choice within that band changes
the result at 5 % by ±0.02 % CO₂. Asking GSS to confirm the coefficient for
the 20 % sensor would close this point.

Set `pressureMbar` to the absolute pressure in the lab (a phone barometer
shows it; weather reports give the sea-level value, which is the wrong
number). Normal weather changes move the result by about ±0.07 % CO₂, so a
fixed value is sufficient. Setting it to 1013 switches the correction off.

## Commissioning

1. Load `ExplorIR_test`. The Serial Monitor (115200 baud) must report the
   multiplier 10 and readings of 0.04–0.10 % in room air. Breathing on the
   sensor should raise the reading above 1 % within a minute.
2. Mount the sensor in the chamber and load `SS3_1_eng_mod6` with `co2set`
   reduced to 2.0. Check that the display shows CO₂ and `Gas ON   2.00 %`.
3. Let the chamber fill. In the log, the ExplorIR raw value and the SCD30
   value should track each other. Note the CO₂ step per pulse and the time to
   reach the setpoint.
4. Test the fail-safe: unplug the sensor cable. Within about 15 s the display
   must show `CO2 SENSOR FAULT` and the valve must stay closed. Plug it back
   in and check that control resumes.
5. Set `co2set` to 5.0. Record fill time, overshoot and the steady-state
   ripple, then adjust `co2gastime`, `co2period` and `co2periodFill`.
6. Compare the reading at 5 % with a reference (a calibrated incubator CO₂
   analyser, or certified 5 % CO₂ calibration gas flushed over the sensor).
7. Run for several days at 37 °C with humidification and watch for drift or
   condensation effects before relying on it for an experiment.

If the reference shows an offset, the sensor can be adjusted with the `X`
command of the test sketch (`X 5000` sets the reading to 5.00 % while the
sensor sits in a known 5 % gas). That adjustment is made at the local
pressure, so `pressureMbar` must then be set to 1013 to avoid correcting
twice.

## Still to verify on the hardware

- Board type and logic voltage; whether Grove port D7 is free.
- The markings on the sensor base (`TX-OUT`, `RX-IN`, `0V`, `VDD`) against
  the wiring table, before the first power-up.
- That the SD card shield is present (the firmware runs without it and shows
  `SdCard = ERROR`).
- The behaviour of the SCD30 above 4 % CO₂. The over-dose guard assumes that
  it holds a value near 4 %. If it does something else, set `scdGuardHigh`
  to 0.
- Dosing dynamics at 5 %: the gas volume per pulse has only been tuned for 2 %.
