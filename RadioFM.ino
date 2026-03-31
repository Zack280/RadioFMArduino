#include <IRremote.h>
#include <Wire.h>
#include <TEA5767.h>
#include <EEPROM.h>
 
// Pin definitions
const int IR_RECEIVE_PIN = 2;
const int P1 = 3;   // Frequency UP button
const int B2 = 4;   // Frequency DOWN button
 
TEA5767 Radio = TEA5767();
String lastDecodedValue = "";
float freq = 95.9;          // Default frequency
const int eepromAddress = 0; // EEPROM address to save freq
 
void setup() {
  Serial.begin(9600);
 
  // IR Receiver
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
 
  // Buttons
  pinMode(P1, INPUT);
  pinMode(B2, INPUT);
 
  // I2C
  Wire.begin();
 
  // Load frequency from EEPROM
 // EEPROM.get(eepromAddress, freq);
  if (freq > 108.00) freq = 78.00;
  Radio.setFrequency(freq);
  Serial.print("Starting frequency: ");
  Serial.println(freq);
 
  // Scan I2C devices once
  scanI2CDevices();
}
 
void loop() {
  handleIR();
 
  // Frequency UP
  if (digitalRead(P1) == HIGH) {
    freq += 0.1;
    EEPROM.put(eepromAddress, freq);
    Radio.setFrequency(freq);
    Serial.print("Frequency increased: ");
    Serial.println(freq);
    delay(200); // Debounce
  }
 
  // Frequency DOWN
  if (digitalRead(B2) == HIGH) {
    freq -= 0.1;
    EEPROM.put(eepromAddress, freq);
    Radio.setFrequency(freq);
    Serial.print("Frequency decreased: ");
    Serial.println(freq);
    delay(200); // Debounce
  }
}
 
// Handle IR remote input
void handleIR() {
  if (IrReceiver.decode()) {
    String decodedValue = decodeKeyValue(IrReceiver.decodedIRData.command);
    if (decodedValue != "ERROR" && decodedValue != lastDecodedValue) {
      Serial.print("IR button pressed: ");
      Serial.println(decodedValue);
      lastDecodedValue = decodedValue;
    }
    IrReceiver.resume(); // Receive next IR value
  }
}
 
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