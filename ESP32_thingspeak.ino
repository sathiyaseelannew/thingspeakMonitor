//Monitor Voltage, Current, Power, Energy_wh, threshold power alert and power ON/OFF in Thingspeak website
#include <WiFi.h>
#include <ThingSpeak.h>

// Wi-Fi Credentials
const char* ssid = "Sathiyaseelan";
const char* password = "nosignal";

// ThingSpeak Configuration
WiFiClient client;
unsigned long channelID = 3134566;
const char* writeAPIKey = "O4RJA3XVRGHULY79";
const char* readAPIKey  = "YX5JHTK3V6MO73ZI";

// Pin Definitions
#define RELAY_PIN 2
#define VOLTAGE_PIN 34
#define CURRENT_PIN 35
unsigned long lastTime;
// Variables
float voltage = 0, current = 0, power = 0,energy_wh=0;

void setup() {
  Serial.begin(115200);
  
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);  // Start with relay OFF

  Serial.println("\n Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\n Wi-Fi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  ThingSpeak.begin(client);
}

void loop() {
  // --- Sensor Readings (example scaling for testing) ---
  voltage = analogRead(VOLTAGE_PIN) * (3.3 / 4095.0)*220; //ZMPT101B 
  current = analogRead(CURRENT_PIN) * (3.3 / 4095.0)*5;//ACS712 5amp
  power = voltage * current;
  
    unsigned long now = millis();
  float elapsedHours = (now - lastTime) / 3600000.0;
  energy_wh += power * elapsedHours;
  lastTime = now;

  Serial.printf("\n📊 V=%.2fV | I=%.2fA | P=%.2fW\n", voltage, current, power);

  // --- Upload sensor data to ThingSpeak ---
  ThingSpeak.setField(1, voltage);
  ThingSpeak.setField(2, current);
  ThingSpeak.setField(3, power);
  ThingSpeak.setField(4, energy_wh);
  ThingSpeak.setField(6, power);//threshold power alert indication

  int writeStatus = ThingSpeak.writeFields(channelID, writeAPIKey);

  if (writeStatus == 200) Serial.println("Data uploaded to ThingSpeak");
  else Serial.println("Error uploading data");

  // --- Ensure Wi-Fi Connection Before Reading ---
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost, reconnecting...");
    WiFi.begin(ssid, password);
   
  }

  // --- Read relay control from ThingSpeak (Field 5) ---
  float controlValue = ThingSpeak.readFloatField(channelID, 5, readAPIKey);
  int readStatus = ThingSpeak.getLastReadStatus();

  Serial.print("ThingSpeak Read Status: ");
  Serial.println(readStatus);
  Serial.print("Control Value: ");
  Serial.println(controlValue);

  if (readStatus == 200) {
    if (controlValue == 1) {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Relay ON");
    } 
    else if (controlValue == 0) {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println(" Relay OFF");
    } 
    else {
      Serial.println(" Invalid control value");
    }
  } Serial.println("energy_wh/1000");//print how much energy consumed in units to predict bill
  delay(15000);
}
