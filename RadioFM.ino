#include <IRremote.h>
#include <Wire.h>
#include <TEA5767.h> // Librairie du module radio
#include <LiquidCrystal.h> // Librairie de l'écran 
#define MAX9744_I2CADDR 0x4B
 
void radioPrintInfo(const tea5767_info_t *info);
 
void radioUpdateConfig(tea5767_config_t *config);
 
// Pin definitions
const int IR_RECEIVE_PIN = 2;
const int P1 = 7;   // Frequency UP button
const int B2 = 8;   // Frequency DOWN button
 
TEA5767 radio(&radioPrintInfo, &radioUpdateConfig);
float foundStations[10];
int stationCount;
int8_t thevol = 23;
float freq = 96.9;
float lastFreq = 101.3;

LiquidCrystal lcd(4, 6, 10, 11, 12, 13);
 
void setup() {
  Serial.begin(9600);
 
 
  // IR Receiver
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
 
  // Buttons
  pinMode(P1, INPUT);
  pinMode(B2, INPUT);
 
  // I2C
  Wire.begin();
  
  // Écran 
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Frequence: ");
  lcd.setCursor(0, 1);
  lcd.print(freq);
  
  // Scan I2C devices once
  scanI2CDevices();
 
  radio.awake();
 
  radio.setFrequency(freq);
 
  if (! setvolume(thevol)) {
    Serial.println("Failed to set volume, MAX9744 not found!");
    while (1);
  }
}


 
void loop() {

  if (abs(freq - lastFreq) > 0.05){  // only update screen if freq changed
    lastFreq = freq;
    lcd.setCursor(0, 1);
    lcd.print(freq);
  }
  
  if (! Serial.available()) return;
  
  // read a character from serial console
  char c = Serial.read();
  
  // increase
  if (c == '+') {
    thevol++;
  }
  // decrease
  else if (c == '-') {
    thevol--;
  }
  // ignore anything else
  else
    return;
    
  if (thevol > 63) thevol = 63;
  if (thevol < 0) thevol = 0;
 
  setvolume(thevol);

 
  stationCount = 0;
  radio.awake();
  for (int i = 0; i < 10; i++) {
    //radio.searchUp();
    tea5767_info_t info;
    radio.getInfo(&info);
    if (info.band_limit_reached) {
      break;
    }
    foundStations[stationCount] = info.mhz;
    stationCount++;
    delay(5000);
  }
 
  int idx = random(0, stationCount);
  radio.setFrequency(foundStations[idx]);
  delay(3000);
 
  radio.mute();
  delay(3000);
 
  idx = random(0, stationCount);
  radio.setFrequency(foundStations[idx]);
  delay(3000);
 
  radio.unmute();
  delay(5000);
 
  for (int i = 0; i < 10; i++) {
    radio.mute();
    radio.searchDown();
    tea5767_info_t info;
    radio.getInfo(&info);
    if (info.band_limit_reached) {
      radio.unmute();
      break;
    }
    radio.unmute();
    delay(5000);
  }
 
  //radio.standby();
  delay(5000);
}
 
boolean setvolume(int8_t v) {
  // cant be higher than 63 or lower than 0
  if (v > 63) v = 63;
  if (v < 0) v = 0;
  
  Serial.print("Setting volume to ");
  Serial.println(v);
  Wire.beginTransmission(MAX9744_I2CADDR);
  Wire.write(v);
  if (Wire.endTransmission() == 0)
    return true;
  else
    return false;
}
 
void radioPrintInfo(const tea5767_info_t *info) {
  Serial.println("**********");
  if (info->muted) {
    Serial.println("Muted!");
  } else if (info->standby) {
    Serial.println("Standby!");
  } else {
    if (info->searching) {
      Serial.println("Searching...");
    } else {
      Serial.print(info->mhz);
      Serial.println("MHz");
    }
  }
  Serial.print("Stereo: ");
  Serial.println(info->stereo ? "Stereo" : "Mono");
  Serial.print("Tune: ");
  Serial.println(info->tune);
  Serial.print("Signal level: ");
  Serial.print(info->signal_level);
  Serial.println("%");
  Serial.println("**********");
}
 
void radioUpdateConfig(tea5767_config_t *config) {
  config->standby = false;
}
 
 
// Handle IR remote input
 
 
// Scan I2C devices once
void scanI2CDevices() {
  byte error;
  int devices = 0;
 
  Serial.println("Scanning I2C bus...");
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
 
    if (error == 0) {
      Serial.print("Device found at address 0x");
      Serial.println(address, HEX);
      devices++;
    }
  }
  if (devices == 0) {
    Serial.println("No I2C devices found. Check wiring and pull-ups!");
  } else {
    Serial.print("Total I2C devices found: ");
    Serial.println(devices);
  }
}
 
// Decode IR button codes
String decodeKeyValue(long result) {
  switch (result) {
    case 0x16: return "0";
    case 0xC: return "1";
    case 0x18: return "2";
    case 0x5E: return "3";
    case 0x8: return "4";
    case 0x1C: return "5";
    case 0x5A: return "6";
    case 0x42: return "7";
    case 0x52: return "8";
    case 0x4A: return "9";
    case 0x9: return "+";
    case 0x15: return "-";
    case 0x7: return "EQ";
    case 0xD: return "U/SD";
    case 0x19: return "CYCLE";        
    case 0x44: return "PLAY/PAUSE";  
    case 0x43: return "FORWARD";  
    case 0x40: return "BACKWARD";  
    case 0x45: return "POWER";  
    case 0x47: return "MUTE";  
    case 0x46: return "MODE";      
    default: return "ERROR";
  }
}