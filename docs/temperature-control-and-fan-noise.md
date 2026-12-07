# Temperature control: slow heating and fan noise

This note explains why the incubator heats too slowly to reach 37 °C, what is
being changed, and how the fan noise is handled. It is based on the
manufacturer documents in this folder, the system diagram and the chamber
geometry. Nothing in it has been measured on the instrument yet; the section
"Measurements to record" lists what is needed to confirm it.

**Status (November 2026):** the controller is a Yexian TCM-M115. A Mean Well
LRS-200-24 supply has been ordered for it. Menu paths below come from the
Chinese manual and are collected in the
[TCM-M115 quick reference](tcm-m115-quick-reference-en.md).

## Summary

The thermoelectric assembly is a 24 V device, but the controller is fed from
a 12 V supply and can pass on at most 80 % of that. The Peltier modules
therefore receive about a sixth of their rated electrical power, which is
less than the chamber loses to the room at 37 °C. The remedy is a dedicated
24 V supply for the temperature controller.

The fans are a separate circuit. They do not pass through the controller,
which has no fan output, so they simply stay on the existing 12 V rail and
are no louder than today. A step-down converter can slow the loud outer fan
further, because that fan does little while the incubator is only heating.

## What the components are designed for

| Component | Relevant data | Source |
| --- | --- | --- |
| Laird SAA-170-24-22, Peltier modules (TEM) | 24 V nominal, 28 V maximum; 6.9 A running, 8.1 A at start; resistance about 3.0–3.5 Ω | Laird data sheets |
| Laird SAA-170-24-22, fans | 24 V; inner (cold side) fan 0.2 A, outer (hot side) fan 0.5 A; about 63 dBA | `laird-saa-170-24-22-tec-datasheet-2019.pdf` |
| Laird terminal block | Poles 1, 2 fan +; 3, 4 TEM +; 5, 6 TEM −; 7, 8 fan − | `laird-saa-170-24-22-tec-datasheet.pdf` |
| Laird requirements | Fuse the supply; ripple 5 % at most; switching the TEM at 0.01 Hz to 5 kHz shortens its life; no reversed current and no PWM on the fan supply | 2019 data sheet |
| Yexian TCM-M115 controller | Supply 5–24 V nominal, 25 V absolute maximum. Smoothed DC output of either polarity, up to 15 A and up to 80 % of the supply voltage. No fan output. Factory default for the maximum output voltage: 1 V | `tcm-standard-datasheet-zh.pdf`, FAQ |
| TCM-M115, its own cooling | Needs help at high current. Reduces its output at a board temperature of 55–60 °C and switches off at about 75 °C | `tcm-user-manual-zh.pdf` section 4.6, manufacturer's product page |
| HDPLEX 250 W GaN ATX supply | +12 V 20 A, +5 V 10 A, +3.3 V 10 A. No 24 V output. 170 × 55 × 25 mm | `hdplex-250w-gan-atx-psu-product-page.pdf` |
| Mean Well LRS-200-24 | 24 V, 8.8 A, adjustable 21.6–28.8 V, no fan. Mains range set by a switch. 215 × 115 × 30 mm | `meanwell-lrs-200-power-supply-datasheet.pdf` |
| System diagram | Shows a 24 V source feeding the TCM, the fans and the relays | `control/SystemDiagram.pdf` |

## Why 37 °C is out of reach on 12 V

| Controller supply | Highest TEM voltage (TCM-M115) | TEM current | Electrical power into the TEM |
| --- | --- | --- | --- |
| 12 V (now) | 9.6 V | about 3 A | about 30 W (16 % of rated) |
| 24 V | 19.2 V | about 6 A | about 110–120 W |

The chamber is 410 × 410 × 560 mm of 5 mm acrylic, about 1.25 m² of surface
and 90 L of volume. A single acrylic wall passes roughly 4–5 W per m² and
kelvin, so holding 37 °C in a 22 °C room costs about 75–95 W through the
walls, before counting the optical table under the base and the cable gland.

In heating mode a Peltier assembly delivers its electrical power plus the
heat it pumps in from the room. Read off the Laird performance curves, the
pumped part at 9.6 V falls from about 90 W with no temperature difference to
nothing at a difference of 20 K, and those curves assume fans at full speed.
Putting the numbers together, the chamber on 12 V levels off roughly
9–12 °C above room temperature, which matches the observation that it creeps
upward for hours and does not arrive. On 24 V the electrical power alone
exceeds the loss.

This is an estimate with rounded heat-transfer coefficients. The plateau
temperature the chamber actually reaches on 12 V is a direct test of it.

## Settings that can make it worse

The supply voltage sets the ceiling, but controller settings can hold the
output far below it. They cost nothing to check on the UIM.

| What the UIM shows while heating | Meaning |
| --- | --- |
| `TC1 PV > Output > Actual Vol` sits at the `Max V` setting | Limited by that setting. If it is still near the 1 V default, this alone explains the problem. |
| Output voltage sits near 80 % of the supply voltage | Limited by the supply: the case described above. |
| Output current sits at the over-current threshold (`OCPC`), voltage below its limit | Limited by the current setting. Raise the threshold. |
| Output well below all limits although the chamber is far from the target | The ramp rate (`Ramp Speed`) or the PID tuning is holding it back. |
| "Over Voltage" error | The over-voltage threshold is at or below the maximum output voltage, or the supply sags. The error stays on the display until the controller is power-cycled. |

The free EasyHost PC software, connected to the controller's RS-232 port,
shows every parameter by name and records voltage, current and temperature
curves.

## Power layout

The decision is to add the 24 V supply next to the controller box and to
leave everything inside the box as it is. Only the two supply wires of the
TCM move.

```
mains ─┬─► HDPLEX in the controller box (unchanged)
       │      12 V ─► fans: Laird poles 1,2 (+) and 7,8 (−)
       │      12 V / 5 V ─► Arduino, relay, gas valve, Raman laser driver
       │
       └─► LRS-200-24, outside the box, terminals covered
              24 V ─► TCM VIN+ / GND
                      TCM TEC+ / TEC− ─► Laird poles 3,4 (TEM +) and 5,6 (TEM −)
```

Both supplies on one switched power strip keeps a single main switch. As far
as this repository documents, the temperature controller and the Arduino
share no signal, so the two supplies need no connection to each other.

### The 24 V unit

The LRS-200-24 does not fit the printed box (215 × 115 × 30 mm against
170 × 55 × 25 mm for the HDPLEX) and should not go into a closed plastic box
in any case: it has no fan and cools through its perforated cover. It stays
outside, standing free.

Its mains and output screw terminals are open to the touch. It needs a
terminal cover before it is used on the bench; printable end caps that hold
an IEC C14 inlet with switch and fuse are common for this supply series
because 3D printers use it. Connect the protective earth. The cover
used here is linked in the
[bill of materials](../README.md#bill-of-materials-highlights).

### Change-over, step by step

1. Set the mains selector switch of the LRS-200-24 (a small slide switch on
   the case) to 230 V before it is ever plugged in. On the 115 V setting,
   220 V mains will damage it.
2. Wire the mains side, fit the terminal cover and power the supply with
   nothing connected. Measure the output and trim it with the adjustment
   potentiometer to 24.0 V or slightly less. The TCM's absolute limit is
   25 V and the supply can be turned up to 28.8 V.
3. Switch everything off. Move the TCM's `VIN+` and `GND` wires from the
   12 V rail to `+V` and `−V` of the new supply, with wire of 1.5 mm² (16
   AWG). Never plug or unplug this connection while the supply is on.
4. Leave the fans and all other loads on the HDPLEX.
5. Switch on. The old settings still apply, so the controller behaves as
   before. With the output off, set the values in the next section, in the
   order given, and save them.
6. Switch the output on and watch output voltage, output current and the
   board temperature (`PCB > Actual Temp`) for the first hour.

A 10 A slow-blow fuse in the 24 V line satisfies Laird's fuse requirement.
The supply's own overload protection and the controller's current limit
already bound the current, so the fuse is a second line of defence and can
be added when convenient.

### Controller settings on 24 V

| Order | Setting | UIM path | Value | Reason |
| --- | --- | --- | --- | --- |
| 1 | Over-voltage threshold | `TC1 PV > OVE Flag > Adj OVPV` | 21 V | Must be raised first; the maximum output voltage cannot exceed it. Must stay below 95 % of the supply. |
| 2 | Maximum output voltage | `TC1 PV > Output > Max V` | 16 V to start, later up to 19 V | 19.2 V is the limit of a TCM-M115 on 24 V. Starting lower keeps the inner heat sink cooler while the fans run slowly. |
| 3 | Over-current threshold | `TC1 PV > OCE Flag > Adj OCPC` | 8 A | Above the 6–6.5 A the TEM draws at 19 V. |
| 4 | Output mode | `TC1 PV > Output > Mode` | Heating | Stops the controller from actively cooling after an overshoot, which matters once the outer fan is slowed. Use the bidirectional mode for targets near or below room temperature. If the chamber cools when it should heat, the two TEM leads are swapped. |
| 5 | Sensor-fault window | `TC1 > RtOCP Flag` | On, 5 °C to 45 °C | Switches the output off if the chamber overheats or the sensor fails. |
| 6 | Ramp rate | `TC1 PV > Set Temp > Ramp Speed` | High enough not to limit | Otherwise it, not the hardware, sets the warm-up time. |
| 7 | PID | `TC1 Menu > PID Menu` | Auto-tune once, chamber closed, target 37 °C | The system changes when the power changes. |

Settings 1 to 4 can only be changed while the output is off. The
manufacturer's own table for a 24 V supply suggests 20 V, 21–22 V and 8 A
for a comparable load, so these values are on the cautious side of it.

Expect the air to reach 37 °C within tens of minutes. The microscope body
and the acrylic follow over one to two hours, and focus will drift until
they have settled.

### Keeping or freeing the HDPLEX supply

Once the TEM is on its own supply, the HDPLEX carries only the fans, the
Arduino, the gas valve and the laser driver, a small fraction of its 250 W.
It could be replaced by two step-down converters on the 24 V supply (24 V to
12 V and 24 V to 5 V); the LRS-200-24 has about 70 W to spare beyond the TEM
and the fans. This is deliberately not done now. The voltage of the gas
valve and the requirements of the laser driver are not documented, there is
no wiring diagram of the box, and the working box would have to be rewired
and re-tested to recover one power supply. The better moment is the second
incubator: build that one with a single 24 V supply, record the wiring, and
retrofit the first box afterwards if the layout proves itself.

## Fans

### What the controller does and does not do

The Laird assembly has separate terminals for the fans (poles 1, 2 and 7, 8)
and for the Peltier modules (poles 3 to 6). The TCM-M115 drives only the
Peltier modules. It has no fan output, and the fans must never be connected
to its output: that voltage varies and reverses, and Laird forbids both
reversed current and PWM on the fan supply. The fans therefore run from a
fixed supply, whatever the controller is doing.

Controllers with fan outputs exist. The Laird PR-59 has two regulated fan
outputs tied to heating and cooling, and the European Thermodynamics
Adaptive JUNIOR (RS 136-0651) has three programmable ones. Both cost several
times as much as the TCM. The Adaptive drives the Peltier with PWM rather
than smoothed DC, and the version RS lists reads type K thermocouples rather
than an NTC. What such a controller would add, slowing the fans when little
heat has to be moved, a step-down converter does for a fraction of the
price. The slow heating came from the 12 V supply, not from the controller,
so replacing the controller is not needed.

### The plan

The two fans do different jobs. The inner fan moves chamber air across the
inner heat sink; it must always run, because it delivers the heat, mixes the
CO₂ and keeps the temperature sensor representative. The outer fan, the
larger 0.5 A unit and probably the main noise source, serves the heat sink in
the room. Laird's incubator application note in this folder states that this
fan is typically switched off in heating mode. With it slow or stopped, the
assembly pumps less heat from the room and works mostly as an electric
heater, which is all a 37 °C incubator needs once 24 V is available.

1. Leave both fans on the 12 V rail when the 24 V supply goes in. Nothing
   changes in noise. The heat sinks are sized for several hundred watts at
   full fan speed, so half speed should be ample for about 100 W; confirm it
   by measuring the inner heat sink temperature during the first warm-up.
2. With the unit running, disconnect each fan briefly to learn which one is
   loud, and check at the terminal block whether the two fans land on
   separate poles (1 and 2 for plus, 7 and 8 for minus) so that they can be
   supplied separately.
3. If the outer fan is the loud one, feed it through an adjustable step-down
   converter with a voltmeter and turn it down until it is quiet. Keep the
   output mode on heating while the outer fan is slowed. Its heat sink then
   runs colder than the room; if moisture condenses on it, give it a few
   volts more.
4. Keep the inner fan at 12 V or above and confirm that it starts every
   time. 24 V fans typically need 10–12 V to start.
5. For work below room temperature both fans must run at 24 V again and the
   output mode must be bidirectional. A switch or a second converter
   setting covers this.

| Way to set the fan speed | Parts | Comment |
| --- | --- | --- |
| Fixed 12 V from the existing supply | None | What is installed now. |
| Adjustable step-down (buck) converter, one per fan | LM2596 module with voltmeter, fed from 24 V or 12 V | Smooth DC, any voltage. The simplest way to trade noise against airflow. From 12 V it reaches about 10.5 V at most. |
| Fast during warm-up, quiet at temperature, switched by the TCM | Relay module on the `TC1TOK` status output, with the alarm window set around the target | Possible without the Arduino. The signal is weak (2–3.3 V through up to 1.5 kΩ, or open-drain on newer boards), so the relay input has to be tested on the bench first. |
| Fast during warm-up, quiet at temperature, switched by the Arduino | Second relay on a free Grove port, a few lines of firmware using the SCD30 temperature | Normally-closed contact to the high voltage, so the fans run fast if the Arduino fails. |

### Protection against a stalled inner fan

On 24 V the inner heat sink receives more than 100 W. If the inner fan
stalls, the chamber sensor sees little change, the controller keeps driving,
and the heat sink overheats. A normally-closed bimetal thermostat (opening at
about 70 °C) clamped to the inner heat sink and wired in series with the NTC
lead makes the reading jump out of the sensor-fault window, and the
controller switches its output off. This only works with `RtOCP` enabled.
Test it by unplugging the NTC with the output on: the output must stop.

## Measurements to record

| Quantity | Now (12 V) | After the change (24 V) |
| --- | --- | --- |
| TCM hardware version (V8.0 or V8.10) | | |
| Supply voltage at the TCM terminals, output off / heating | | |
| `Max V`, `OVPV`, `OCPC` | | |
| Output mode, `Ramp Speed`, `RtOCP` window | | |
| PID values after auto-tuning | | |
| TEM voltage and current while heating | | |
| Fan voltages; does each fan start every time? | | |
| Room temperature and chamber temperature after 2 h | | |
| Time for the air to reach 37 °C | | |
| Inner heat sink temperature at full output | | |
| TCM board temperature after 1 h at full output | | |

Measure the TEM voltage with a battery-powered multimeter only: neither
output terminal of the controller is at ground.

The Arduino logs the chamber temperature every few seconds to the SD card
and the serial port, so the warm-up curve can be taken from there.

## Documentation gaps

- The power supplies are not in the bill of materials, and the system
  diagram shows 24 V where a 12 V supply is installed. It is unclear which
  voltage the gas valve coil is rated for and what the Raman laser driver
  draws.
- There is no wiring diagram of the controller box: supply distribution, the
  Laird terminal block, the NTC type and its position in the chamber.
- The controller's saved settings and hardware version are not written down.
- The UIM parameter list (Chinese–English) from the manufacturer is still
  missing; see [external-references.md](external-references.md).
