/*
    SS3_1_eng_mod6.ino
    IncuTEC gas controller: CO2 measured with a GSS ExplorIR-M (0-20 %) NDIR sensor on a UART.

    Based on SS3_eng.ino, control programm for an anaerobic box
    Copyright (c) 2020 Achim Herrmann
    Author     : Achim Herrmann
    Create Time: October 2020
    Change Log : mod4/mod5 (2025, Wenzel Lab): SCD30 CO2 sensor, pulsed CO2 dosing.
                 mod6 (2026, Wenzel Lab): ExplorIR-M CO2 sensor on SoftwareSerial, pressure
                 compensation, fail-safe valve handling, watchdog, no dynamic Strings.
                 The unused anaerobic-chamber control (N2/H2 gassing, airlock) was removed
                 from this file; it is still available in control/ReferencesCodes/.
    The MIT License (MIT)
    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:
    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.
    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
    THE SOFTWARE.

    Hardware this sketch expects (see docs/co2-sensor-explorir-m-integration.md):
      - ATmega328P board (Arduino Uno / Seeeduino) with Grove Base Shield and SD shield
      - ExplorIR-M on SoftwareSerial, Grove port D7:  D7 <- sensor Tx_Out,  D8 -> sensor Rx_In
        (through a 3.3 V <-> 5 V level shifter if the board runs on 5 V)
      - SCD30 on I2C: now used for temperature and humidity; its CO2 value (valid only
        up to 4 %) is logged as a cross-check and used as an over-dose guard
      - gas-control switch on D2, relay of the CO2 valve on D3, O2 sensor on A0, H2 sensor on A2
*/

#include <Wire.h>
#include <SPI.h>                  // SPI communication library for SD card
#include <SD.h>                   // SD library
#include <SoftwareSerial.h>       // UART for the ExplorIR-M CO2 sensor
#include <avr/wdt.h>              // watchdog
#include "DS1307.h"               // Real clock module library
#include <SeeedOLED.h>            // Oled display library
#include "SCD30.h"                // SCD30 library (temperature, humidity, CO2 cross-check)

//--------------------------------------------------------------------------------------------------
// Control parameters (the values you are most likely to change)
//--------------------------------------------------------------------------------------------------
const float co2set        = 5.0;          // CO2 setpoint in %
const int   co2period     = 20;           // loops (about 3 s each) between CO2 pulses near the setpoint
const int   co2periodFill = 20;           // loops between pulses during the initial fill (below co2fillBelow x setpoint).
                                          // Same as co2period by default; lower it (e.g. 7) for a faster fill once the
                                          // %CO2 step per pulse is known from the log.
const float co2fillBelow  = 0.80;         // fraction of the setpoint below which co2periodFill is used
const int   co2gastime    = 300;          // CO2 pulse length in milliseconds (one third of it within 10 % of the setpoint)

// Absolute air pressure at the instrument in mbar (NOT the sea-level "QNH" of weather reports).
// Santiago, about 570 m: around 950 mbar. Set to 1013.0 to switch the correction off.
const float pressureMbar  = 950.0;

// Over-dose guard using the old SCD30: if the SCD30 reads at least scdGuardHigh while the
// ExplorIR reads less than scdGuardLow, the two sensors grossly disagree and dosing stops.
// Set scdGuardHigh to 0 to disable the guard (for example if the SCD30 is removed).
const float scdGuardHigh  = 3.8;          // % CO2 (the SCD30 saturates at 4 %)
const float scdGuardLow   = 2.0;          // % CO2

//--------------------------------------------------------------------------------------------------
// Pins
//--------------------------------------------------------------------------------------------------
const byte interruptor = 2;               // Gas-control switch pin (HIGH = CO2 control on)
const byte rele        = 3;               // Relay pin of the CO2 valve
const byte ChipSelect  = 4;               // Pin mounting the SD-Card
const byte co2RxPin    = 7;               // Arduino RX  <-  ExplorIR pin 2 (Tx_Out)   Grove D7, yellow wire
const byte co2TxPin    = 8;               // Arduino TX  ->  ExplorIR pin 1 (Rx_In)    Grove D7, white wire
const int  pinAdc      = A0;              // PIN used for the O2 sensor
const int  H2Pin       = A2;              // PIN used for the H2 sensor

//--------------------------------------------------------------------------------------------------
// Sensor setup
//--------------------------------------------------------------------------------------------------
//ExplorIR-M CO2 sensor
SoftwareSerial co2Serial(co2RxPin, co2TxPin);
const unsigned long co2TimeoutMs = 10000; // no valid reading for this long -> sensor fault, valve stays closed
unsigned int  co2Multiplier = 0;          // ppm per count reported by the sensor ("." command); 0 = not initialised
unsigned long co2LastGoodMs = 0;
boolean co2HaveReading = false;
boolean co2Valid = false;                 // true while a fresh, plausible ExplorIR reading is available
boolean co2Mismatch = false;              // true while the SCD30 over-dose guard is tripped
float co2general = 0;                     // CO2 in %, pressure compensated (this value is controlled)
float co2raw = 0;                         // CO2 in %, as reported by the sensor
byte  co2RetryCountdown = 0;
byte  co2FailCount = 0;

//SCD30 (temperature, humidity, CO2 cross-check)
float temper = 0;
float humidity = 0;
float co2scd = 0;                         // CO2 in % from the SCD30 (meaningful only below 4 %)
unsigned long scdLastGoodMs = 0;
boolean scdHaveReading = false;
boolean scdValid = false;

//H2 SetUp
const float R0 = 3.8;                     // Resting resistance of H2 Sensors. Determine by using "H2 setup"
float H2ratio = 0;
float H2sensor_volt = 0;

//O2 SetUP
const float VRefer = 3.3;                 // voltage of connected to the O2 sensor
const int numReadings = 10;               // Average of number of readings
float readings[numReadings];              // single sensor readings
int OxReadIndex = 0;                      // Index of current reading
float OxTotal = 0;                        // running total
float OxAverage = 0;                      // average of readings so far
float OxValue = 0;                        // Oxygen in %

//Display setUP (8 rows of 16 characters)
//  row 0: Temperature        row 4: CO2 concentration
//  row 1: Relative Humidity  row 5: Status of the CO2 controller
//  row 2: Oxygen%            row 6: (SD) errorcodes
//  row 3: H2 indicator       row 7: time and date
char oledLine[17];                        // text of the row that is being written
const byte TimeLine = 7;                  // eight line in Oled display: date
boolean timeDisplayIni = false;           // 0 declares dots have to be rewriten for time display

//SD SetUp
DS1307 clock;
File mySD;                                // variable for working with file object
boolean SdUberschrift = false;
const byte SdWriteFrequenzy = 1;          // A reading is saved every x loops
boolean sdOk = false;

//Control state
int counter = 0;                          // loops since the last CO2 pulse
int lastPulseMs = 0;                      // length of the CO2 pulse given in this loop (0 = none), for the log
byte TaktS = 0;                           // loop counter till 60

//--------------------------------------------------------------------------------------------------
// Small helpers
//--------------------------------------------------------------------------------------------------
// Free RAM between heap and stack (printed once at start-up; should stay above about 300 bytes)
extern int __heap_start, *__brkval;
int freeRam(){
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

// Pads the text in oledLine with spaces to 16 characters and writes it to a row of the display
void showLine(byte row){
  byte n = strlen(oledLine);
  while(n < 16){
    oledLine[n++] = ' ';
  }
  oledLine[16] = 0;
  SeeedOled.setTextXY(row,0);
  SeeedOled.putString(oledLine);
}

// Shows a fixed text on a row
void showText(byte row, PGM_P text){
  strncpy_P(oledLine, text, 16);
  oledLine[16] = 0;
  showLine(row);
}

// Shows "label" + number (width 5, 2 decimals) + "unit" on a row
void showValue(byte row, PGM_P label, float value, PGM_P unit){
  char num[12];
  dtostrf(value, 5, 2, num);
  num[7] = 0;                                                    // never more than 7 characters of number
  snprintf_P(oledLine, 17, PSTR("%S%s%S"), label, num, unit);
  showLine(row);
}

//--------------------------------------------------------------------------------------------------
// ExplorIR-M CO2 sensor (GSS, UART 9600 8N1, commands end with CR LF, answers look like " Z 00500\r\n")
//--------------------------------------------------------------------------------------------------
// Parses an answer line. Accepts only: optional spaces, the expected letter, spaces, exactly 5 digits.
boolean explorirParse(const char *p, char tag, long *value){
  while(*p == ' '){ p++; }
  if(*p != tag){ return false; }
  p++;
  if(*p != ' '){ return false; }
  while(*p == ' '){ p++; }
  long v = 0;
  byte digits = 0;
  while(*p >= '0' && *p <= '9'){
    v = v * 10 + (*p - '0');
    digits++;
    p++;
  }
  if(digits != 5){ return false; }
  if(*p != 0 && *p != ' '){ return false; }
  *value = v;
  return true;
}

// Sends a command and waits for the answer that starts with "tag". Other lines are ignored.
boolean explorirQuery(const __FlashStringHelper *cmd, char tag, long *value, unsigned int timeoutMs){
  char rx[22];
  byte n = 0;
  while(co2Serial.available()){ co2Serial.read(); }              // drop old bytes
  co2Serial.print(cmd);
  co2Serial.print(F("\r\n"));
  unsigned long t0 = millis();
  while(millis() - t0 < timeoutMs){
    if(!co2Serial.available()){ continue; }
    char c = co2Serial.read();
    if(c == '\n'){
      rx[n] = 0;
      if(explorirParse(rx, tag, value)){ return true; }
      n = 0;
    }
    else if(c != '\r' && n < sizeof(rx) - 1){
      rx[n++] = c;
    }
  }
  return false;
}

// Puts the sensor into polling mode, switches auto-zero off, reads the ppm multiplier.
boolean explorirInit(){
  long v;
  co2Multiplier = 0;
  wdt_reset();
  // A new sensor streams two readings per second (mode K 1). Polling mode (K 2) is stored
  // by the sensor, so the command is only sent if the sensor is found streaming.
  while(co2Serial.available()){ co2Serial.read(); }
  delay(700);
  if(co2Serial.available()){
    boolean polled = false;
    for(byte i = 0; i < 3 && !polled; i++){
      polled = explorirQuery(F("K 2"), 'K', &v, 500) && v == 2;
    }
    if(!polled){ return false; }
  }
  wdt_reset();
  // Auto-zero assumes that the sensor regularly sees fresh air. An incubator sits at 5 % CO2,
  // so it must stay off (it is off by default; the answer " @ 0" is not checked).
  explorirQuery(F("@ 0"), '@', &v, 200);
  // Multiplier that converts the "Z" counts into ppm (10 for the 0-20 % sensor)
  if(!explorirQuery(F("."), '.', &v, 400)){ return false; }
  if(v != 1 && v != 10 && v != 100){ return false; }
  // Pressure is compensated in this sketch, so the sensor's own compensation value must be
  // the neutral default 8192. It is only rewritten if someone changed it.
  long s;
  if(explorirQuery(F("s"), 's', &s, 400) && s != 8192){
    explorirQuery(F("S 8192"), 'S', &s, 600);
  }
  co2Multiplier = (unsigned int)v;
  Serial.print(F("# ExplorIR ok, multiplier "));
  Serial.println(co2Multiplier);
  return true;
}

// Pressure (and concentration) compensation after the ExplorIR-M data sheet:
//   C2 = C1 / (1 + Y * (1013 - P)),  C in ppm, P in mbar
// Below 1500 ppm Y is the data-sheet polynomial. Above 1500 ppm the constant -0.00135 is used:
// the 6th-order polynomial printed in the data sheet gives -0.00131 ... -0.00138 between 0.15 %
// and 3 % CO2 but diverges above about 4 % when evaluated in ppm (see the integration notes).
float pressureCompensate(float ppm){
  float y;
  if(ppm < 1500.0){
    y = (((2.6661e-16 * ppm - 1.1146e-12) * ppm + 1.7397e-9) * ppm - 1.2556e-6) * ppm - 9.8754e-4;
  }
  else{
    y = -0.00135;
  }
  return ppm / (1.0 + y * (1013.0 - pressureMbar));
}

// Reads the filtered CO2 value. Updates co2raw, co2general, co2Valid.
void readCO2(){
  long counts;
  if(co2Multiplier == 0){                                        // sensor not (yet) initialised
    if(co2RetryCountdown > 0){
      co2RetryCountdown--;
    }
    else if(!explorirInit()){
      co2RetryCountdown = 10;                                    // try again in about 30 s
    }
  }
  if(co2Multiplier != 0){
    boolean ok = false;
    if(explorirQuery(F("Z"), 'Z', &counts, 300)){
      float ppm = (float)counts * co2Multiplier;
      if(ppm <= 250000.0){                                       // 0-20 % sensor: anything above is not a real reading
        co2raw = ppm / 10000.0;
        co2general = pressureCompensate(ppm) / 10000.0;
        co2LastGoodMs = millis();
        co2HaveReading = true;
        ok = true;
      }
    }
    if(ok){
      co2FailCount = 0;
    }
    else if(++co2FailCount >= 4){                                // sensor lost: start again with the initialisation
      co2FailCount = 0;
      co2Multiplier = 0;
      Serial.println(F("# ExplorIR lost"));
    }
  }
  co2Valid = co2HaveReading && (millis() - co2LastGoodMs < co2TimeoutMs);
}

//--------------------------------------------------------------------------------------------------
// Functions of the sensors and the display
//--------------------------------------------------------------------------------------------------
float readO2Vout(){                                                // rutines for O2 measurment [4]
  long sum = 0;
  for(int i=0; i<32; i++){
    sum += analogRead(pinAdc);
  }
  sum >>= 5;
  float MeasuredVout = sum * (VRefer / 1023.0);
  return MeasuredVout;
}

float readConcentration(){
  // Vout samples are with reference to 3.3V
  float MeasuredVout = readO2Vout();
  float Concentration = MeasuredVout * 0.21 / 1.0;  // 0.21/1.0 are used because VRefer is 3.3 instead of 5.0. In the case VRefer = 5.0 should be use 0.2/1.452 similar to what can be seen on the Grove wiki.
  if(Concentration < 0){
    Concentration = 0;
  }
  OxTotal = OxTotal - readings[OxReadIndex];        // substract last reading
  readings[OxReadIndex] = Concentration*100;        // read from sensor
  OxTotal = OxTotal + readings[OxReadIndex];        // add reading to tal
  OxReadIndex = OxReadIndex + 1;                    // ready to write next reading
  if (OxReadIndex >= numReadings){                  // resets after 10 readings to start again
    OxReadIndex = 0;
  }
  OxAverage = OxTotal / numReadings;                // calculate average
  return OxAverage;                                 // returns average
}

void readSensors(){
  //H2 measurement--------------------------------------------------------------------------
  float RS_gas;                                                     // Get value of RS in a GAS
  int H2sensorValue = analogRead(H2Pin);
  H2sensor_volt = (float)H2sensorValue/1024*5.0;
  if (H2sensor_volt > 0){
    RS_gas = (5.0-H2sensor_volt)/H2sensor_volt;                     // omit *RL
    H2ratio = RS_gas/R0;                                            // ratio = RS/R0
  }

  //Display H2
  PGM_P h2Label;
  if (H2sensor_volt <= 0){
    h2Label = PSTR("H2:  ERR");
  }
  else if(H2ratio > 5){
    h2Label = PSTR("H2: NONE");
  }
  else if(H2ratio > 0.075){
    h2Label = PSTR("H2:  LOW");
  }
  else{
    h2Label = PSTR("H2: NORM");
  }
  showValue(3, h2Label, H2ratio, PSTR(""));

  //O2 measurment--------------------------------------------------------------------------------------------------------------
  OxValue = readConcentration();
  showValue(2, (OxValue < 10) ? PSTR("OxLvl  ") : PSTR("OxLvl "), OxValue, PSTR(" %"));

  //Temp and Hum measurement (SCD30)--------------------------------------------------------------------------------------------
  float result[3] = {0};
  if (scd30.isAvailable()) {
    scd30.getCarbonDioxideConcentration(result);          //SCD30: CO2 ppm, temperature, humidity
    if(result[1] > -40 && result[1] < 125 && result[2] >= 0 && result[2] <= 100){
      co2scd = result[0]/10000;
      temper = result[1];
      humidity = result[2];
      scdLastGoodMs = millis();
      scdHaveReading = true;
    }
  }
  scdValid = scdHaveReading && (millis() - scdLastGoodMs < 15000);

  //Display temperature
  if(!scdValid){
    showText(0, PSTR("Temp  NO SENSOR"));
  }
  else if(temper < -10 || temper > 80){
    showText(0, PSTR("Temp RANGE ERROR"));
  }
  else{
    showValue(0, PSTR("Temp "), temper, PSTR(" *C"));
  }

  //Display humidity
  if(!scdValid){
    showText(1, PSTR("Hum   NO SENSOR"));
  }
  else if(humidity >= 100){
    showText(1, PSTR("Hum  RANGE HIGH"));
  }
  else{
    showValue(1, PSTR("Hum  "), humidity, PSTR(" %"));
  }

  //CO2 measurement (ExplorIR-M)----------------------------------------------------------------------------------------------
  readCO2();

  // Over-dose guard: the SCD30 is at (or near) its 4 % limit while the ExplorIR still reads low
  co2Mismatch = (scdGuardHigh > 0) && scdValid && co2Valid && (co2scd >= scdGuardHigh) && (co2general < scdGuardLow);

  //Display CO2
  if(co2Valid){
    showValue(4, PSTR("CO2 "), co2general, PSTR(" %"));
  }
  else{
    showText(4, PSTR("CO2  --.-- %"));
  }
}

void printTime(byte timeLine){                                    //sets the line to display the time
   if(timeDisplayIni == false){                                   //0 declares dots have to be rewriten for time display            // puts characters for time display
    SeeedOled.setTextXY(timeLine,0);
    SeeedOled.putString("  :      .  .");
    timeDisplayIni = true;
    }
  clock.getTime();                                                //pulls data for time from RTC module
  SeeedOled.setTextXY(timeLine,0);                                //prints hour
  if(clock.hour>=10){
    SeeedOled.putNumber(clock.hour);
  }
  else{
    SeeedOled.putNumber(0);
    SeeedOled.setTextXY(timeLine,1);
    SeeedOled.putNumber(clock.hour);
  }

  SeeedOled.setTextXY(timeLine,3);                                  //prints mins
  if(clock.minute>=10){
    SeeedOled.putNumber(clock.minute);
  }
  else{
    SeeedOled.putNumber(0);
    SeeedOled.setTextXY(timeLine,4);
    SeeedOled.putNumber(clock.minute);
  }

  SeeedOled.setTextXY(timeLine,7);                                  //prints day
  if(clock.dayOfMonth>=10){
    SeeedOled.putNumber(clock.dayOfMonth);
  }
  else{
    SeeedOled.putNumber(0);
    SeeedOled.setTextXY(timeLine,8);
    SeeedOled.putNumber(clock.dayOfMonth);
  }

  SeeedOled.setTextXY(timeLine,10);                                 //prints month
  if(clock.month>=10){
    SeeedOled.putNumber(clock.month);
  }
  else{
    SeeedOled.putNumber(0);
    SeeedOled.setTextXY(timeLine,11);
    SeeedOled.putNumber(clock.month);
  }
  SeeedOled.setTextXY(timeLine,13);
  SeeedOled.putNumber(clock.year);
}

//--------------------------------------------------------------------------------------------------
void setup(){
  pinMode(rele,OUTPUT);                               // Relay pin setting
  digitalWrite(rele, LOW);                            // CO2 valve closed before anything else happens
  pinMode(interruptor,INPUT);                         // Switch pin setting

  wdt_disable();
  Serial.begin(115200);                               // start serial for output
  delay(150);
  /* Power up,delay 150ms,until voltage is stable */
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);                   // a stuck I2C bus must not freeze the controller
#endif
  delay(600);

  clock.begin();
  delay(100);

  scd30.initialize();                                 // Initialize Temp, Hum (and CO2 cross-check) sensor
  SeeedOled.init();                                   // initialze SEEED OLED display
  SeeedOled.setNormalDisplay();                       // Set display to normal mode (i.e non-inverse mode)
  SeeedOled.setPageMode();                            // Set addressing mode to Page Mode
  SeeedOled.clearDisplay();                           // cleares the display

  pinMode(10,OUTPUT);                                 // Pin 10 is reserved for SD card; DONT USE
  sdOk = SD.begin(ChipSelect);

  //ONLY USE ONCE TO SET UP CLOCK!!!!
  /*clock.fillByYMD(2026,11,23);       //Nov 23,2026
   clock.fillByHMS(10,28,00);          //10:28 00"
   clock.fillDayOfWeek(MON);           //Monday
   clock.setTime(); */                 //write time to the RTC chip

  for (int thisReading = 0; thisReading < numReadings; thisReading++){
    readings[thisReading] = 0;
  }

  co2Serial.begin(9600);                              // ExplorIR-M: 9600 baud, 8N1
  Serial.println(F("# IncuTEC SS3_1_eng_mod6 (ExplorIR-M)"));
  Serial.print(F("# co2set % ="));          Serial.print(co2set);
  Serial.print(F("  pressure mbar ="));     Serial.print(pressureMbar);
  Serial.print(F("  free RAM ="));          Serial.println(freeRam());
  Serial.println(F("# counter,Temp,%CO2,%CO2 raw,%CO2 SCD30,CO2 ok,valve ms"));
  explorirInit();                                     // if this fails it is repeated from the loop

  wdt_enable(WDTO_8S);                                // restart the controller if the loop ever hangs
}
//---------------------------------------------------------------------------------------------------------------

void loop(){
  wdt_reset();
  readSensors();

  // CO2 control--------------------------------------------------------------------------------------
  // The valve is only ever opened for one short pulse, and only with a fresh, plausible CO2 reading.
  lastPulseMs = 0;
  boolean gasOn = (digitalRead(interruptor) == HIGH);
  if(gasOn && co2Valid && !co2Mismatch && co2general < co2set){
    int period = (co2general < co2fillBelow * co2set) ? co2periodFill : co2period;
    if(counter >= period){
      if(co2general < 0.9 * co2set){
        lastPulseMs = co2gastime;
      }
      else{                                               // If the difference between the current concentration and the set point is less than 10%, the gas injection time is reduced to one third.
        lastPulseMs = co2gastime / 3;
      }
      digitalWrite(rele, HIGH);
      delay(lastPulseMs);
      digitalWrite(rele, LOW);
      counter = 0;
    }
    else{
      counter = counter + 1;
    }
  }
  else{
    digitalWrite(rele, LOW);
    counter = 0;
  }

  // Status line of the controller
  if(!co2Valid){
    showText(5, PSTR("CO2 SENSOR FAULT"));
  }
  else if(co2Mismatch){
    showText(5, PSTR("CO2 MISMATCH!"));
  }
  else{
    showValue(5, gasOn ? PSTR("Gas ON  ") : PSTR("Gas OFF "), co2set, PSTR(" %"));
  }

  //SD data save--------------------------------------------------------------------------------------------------
  mySD = SD.open("DataLog.txt", FILE_WRITE);
  if (mySD){                                              // if SD card is mounted save state and display OK otherwise display SD error and continue
    sdOk = true;
    //writeFunktion
    if(SdUberschrift == false){                           // SD headline
      mySD.println(F("h,min,s,d,month,s since start,Temp,rHum,Ox,H2 rV,%CO2,%CO2 raw,%CO2 SCD30,CO2 ok,valve ms"));
      SdUberschrift = true;
    }
    if(TaktS % SdWriteFrequenzy == 0){                    // Saves a reading every x loops as defined at startup
      //Time and datum
      mySD.print(clock.hour);mySD.print(',');mySD.print(clock.minute);mySD.print(',');mySD.print(clock.second);mySD.print(',');mySD.print(clock.dayOfMonth);mySD.print(',');mySD.print(clock.month);mySD.print(',');mySD.print(millis()/1000);mySD.print(',');
      //Data
      mySD.print(temper);mySD.print(',');
      mySD.print(humidity);mySD.print(',');
      mySD.print(OxValue);mySD.print(',');
      mySD.print(H2ratio);mySD.print(',');
      mySD.print(co2general);mySD.print(',');
      mySD.print(co2raw);mySD.print(',');
      mySD.print(co2scd);mySD.print(',');
      mySD.print(co2Valid && !co2Mismatch);mySD.print(',');
      mySD.println(lastPulseMs);
    }
    mySD.close();
  }
  else{
    sdOk = false;                                         // Display error if sd card is not mounted
    SdUberschrift = false;
    if(TaktS == 59){                                      // Tries to mount the sd card again every 60 loops
      SD.begin(ChipSelect);
    }
  }
  showText(6, sdOk ? PSTR("SdCard = OK") : PSTR("SdCard = ERROR"));
  wdt_reset();

  //Time and date on the last row of the display
  printTime(TimeLine);                       //displays the time in row x (currently 7)

  //Serial print and plot-------------------------------------------------------
  Serial.print(counter);
  Serial.print(',');
  Serial.print(temper);
  Serial.print(',');
  Serial.print(co2general);
  Serial.print(',');
  Serial.print(co2raw);
  Serial.print(',');
  Serial.print(co2scd);
  Serial.print(',');
  Serial.print(co2Valid && !co2Mismatch);
  Serial.print(',');
  Serial.println(lastPulseMs);

  //Refresh frequency
  wdt_reset();
  delay(2000);

  if(TaktS < 59){
    TaktS = TaktS + 1;                        //counts loops
  }
  else{
    TaktS = 0;
  }
}
