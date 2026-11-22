/*
    ExplorIR_test.ino
    Bench test and serial bridge for the GSS ExplorIR-M CO2 sensor (IncuTEC, Wenzel Lab, 2026).
    MIT License.

    Use this sketch to check the wiring of a new sensor BEFORE loading the incubator
    controller (SS3_1_eng_mod6). It needs nothing but the Arduino and the sensor.

    Wiring (same as the controller, Grove port D7):
        Arduino D7  <-  ExplorIR pin 2 (Tx_Out)
        Arduino D8  ->  ExplorIR pin 1 (Rx_In)
        GND         --  ExplorIR pin 3
        supply      --  ExplorIR pin 4 (3.3 V to 5 V)
      On a 5 V Arduino the two data lines go through a 3.3 V <-> 5 V level shifter.

    Serial Monitor: 115200 baud, line ending "Newline" or "Both NL & CR".
      - Every 2 seconds a reading is requested and printed in ppm and %.
      - Anything you type is sent to the sensor as a command and the answer is shown, e.g.
            .        multiplier (10 for the 0-20 % sensor)
            Y        firmware version and serial number
            s        pressure compensation value (8192 = neutral, leave it there)
            a        digital filter setting (16 = default)
            @        auto-zero settings (must stay off for an incubator: "@ 0")
        The following commands CHANGE THE CALIBRATION of the sensor. Only use them deliberately:
            G        zero in fresh air (sensor assumes 400 ppm)
            U        zero in pure nitrogen
            X 5000   set the reading to a known concentration (value = ppm / multiplier,
                     so 5000 means 5.00 % for the 0-20 % sensor)
      - Type  #  to pause or resume the automatic readings.
*/

#include <SoftwareSerial.h>

const byte co2RxPin = 7;                  // Arduino RX  <-  ExplorIR pin 2 (Tx_Out)
const byte co2TxPin = 8;                  // Arduino TX  ->  ExplorIR pin 1 (Rx_In)
SoftwareSerial co2Serial(co2RxPin, co2TxPin);

long multiplier = 10;
boolean autoRead = true;
unsigned long lastRead = 0;
char cmd[24];
byte cmdLen = 0;

// Sends a command and copies whatever the sensor answers to the Serial Monitor.
// If "value" is given, the number of the first answer line that starts with "tag" is stored.
boolean sendCommand(const char *text, char tag, long *value, unsigned int waitMs){
  boolean found = false;
  char rx[40];
  byte n = 0;
  while(co2Serial.available()){ co2Serial.read(); }
  co2Serial.print(text);
  co2Serial.print(F("\r\n"));
  unsigned long t0 = millis();
  while(millis() - t0 < waitMs){
    if(!co2Serial.available()){ continue; }
    char c = co2Serial.read();
    if(c == '\n'){
      rx[n] = 0;
      n = 0;
      char *p = rx;
      while(*p == ' '){ p++; }
      if(value != NULL){
        if(!found && *p == tag){
          *value = atol(p + 1);
          found = true;
        }
      }
      else{
        Serial.print(F("   sensor: "));
        Serial.println(rx);
      }
    }
    else if(c != '\r' && n < sizeof(rx) - 1){
      rx[n++] = c;
    }
  }
  return found;
}

void setup(){
  Serial.begin(115200);
  co2Serial.begin(9600);
  delay(1500);                                              // the sensor needs 1.2 s after power-up
  Serial.println(F("ExplorIR-M test. Type a sensor command, or # to pause the readings."));

  long v;
  // Polling mode: the sensor keeps measuring but only answers when asked (the mode is stored by the sensor)
  if(sendCommand("K 2", 'K', &v, 600)){
    Serial.println(F("Sensor answers. Polling mode (K 2) set."));
  }
  else{
    Serial.println(F("NO ANSWER from the sensor: check supply, GND, and that RX and TX are crossed."));
  }
  if(sendCommand(".", '.', &v, 400)){
    multiplier = v;
    Serial.print(F("Multiplier: "));
    Serial.print(multiplier);
    Serial.println(multiplier == 10 ? F("  (as expected for the 0-20 % sensor)") : F("  (NOT 10: is this the 0-20 % sensor?)"));
  }
  if(sendCommand("s", 's', &v, 400)){
    Serial.print(F("Pressure compensation value: "));
    Serial.print(v);
    Serial.println(v == 8192 ? F("  (neutral)") : F("  (not 8192: the controller will reset it)"));
  }
  if(sendCommand("a", 'a', &v, 400)){
    Serial.print(F("Digital filter: "));
    Serial.println(v);
  }
  Serial.println(F("Auto-zero settings:"));
  sendCommand("@", '@', NULL, 400);
}

void loop(){
  // Commands typed in the Serial Monitor
  while(Serial.available()){
    char c = Serial.read();
    if(c == '\n' || c == '\r'){
      if(cmdLen > 0){
        cmd[cmdLen] = 0;
        cmdLen = 0;
        if(cmd[0] == '#'){
          autoRead = !autoRead;
          Serial.println(autoRead ? F("Readings on") : F("Readings paused"));
        }
        else{
          Serial.print(F(">> "));
          Serial.println(cmd);
          sendCommand(cmd, 0, NULL, 1500);
        }
      }
    }
    else if(cmdLen < sizeof(cmd) - 1){
      cmd[cmdLen++] = c;
    }
  }

  // Automatic reading
  if(autoRead && millis() - lastRead >= 2000){
    lastRead = millis();
    long counts;
    if(sendCommand("Z", 'Z', &counts, 300)){
      long ppm = counts * multiplier;
      Serial.print(F("CO2 "));
      Serial.print(ppm);
      Serial.print(F(" ppm = "));
      Serial.print(ppm / 10000.0, 3);
      Serial.println(F(" %  (not pressure compensated)"));
    }
    else{
      Serial.println(F("no reading"));
    }
  }
}
