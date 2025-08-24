// BLYNK Setup
#define BLYNK_TEMPLATE_ID "TMPL3oTVfDPGk"
#define BLYNK_TEMPLATE_NAME "hybrid smart shoes"
#define BLYNK_AUTH_TOKEN "Fy9DrMSPlw60Kq42yxmO-5CBU0iqRfKN"

#include <Wire.h>
#include <MPU6050.h>
#include <SoftwareSerial.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

MPU6050 mpu;
SoftwareSerial sim800l(16, 17); // RX, TX for SIM800L

// Wi-Fi Credentials
char ssid[] = "Divine";        
char pass[] = "12345678";    

// Blynk Timer
BlynkTimer timer;

// Pins
#define BUTTON_PIN 4
#define SHOCK_PIN 5
#define BUZZER_PIN 18
#define IR_SENSOR_PIN 19

// Variables
int stepCount = 0;
float prevAccY = 0;
unsigned long lastStepTime = 0;
unsigned long lastFallTime = 0;
bool fallDetected = false;

// Function to send data to Blynk every second
void sendToBlynk() {
  Blynk.virtualWrite(V0, stepCount);          // Step count
  Blynk.virtualWrite(V1, fallDetected ? 1 : 0); // Fall status
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  mpu.initialize();

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(SHOCK_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IR_SENSOR_PIN, INPUT);

  sim800l.begin(9600);

  if (mpu.testConnection()) {
    Serial.println("MPU6050 Connected");
  } else {
    Serial.println("MPU6050 Connection Failed");
  }

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(1000L, sendToBlynk); // Send data every 1 sec
}

void loop() {
  Blynk.run();
  timer.run();

  // MPU6050 Reading
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  float accY = ay / 16384.0;

  // Step Counter
  if (abs(accY - prevAccY) > 0.25 && millis() - lastStepTime > 300) {
    stepCount++;
    lastStepTime = millis();
    Serial.print("Step Count: ");
    Serial.println(stepCount);
  }
  prevAccY = accY;

  // Fall Detection
  float accTotal = sqrt(ax * ax + ay * ay + az * az) / 16384.0;
  if (accTotal < 0.5 && millis() - lastFallTime > 5000) {
    fallDetected = true;
    lastFallTime = millis();
    sendEmergencyAlert("Fall detected!");
  }

  // Button for Self-Defense Shock
  if (digitalRead(BUTTON_PIN) == LOW) {
    activateSelfDefense();
  }

  // IR Obstacle Detection
  if (digitalRead(IR_SENSOR_PIN) == LOW) {
    digitalWrite(BUZZER_PIN, HIGH); // Obstacle detected
  } else {
    digitalWrite(BUZZER_PIN, LOW); // Clear path
  }

  delay(50);
}

// Shock Trigger Function
void activateSelfDefense() {
  digitalWrite(SHOCK_PIN, HIGH);
  delay(2000);
  digitalWrite(SHOCK_PIN, LOW);
  sendEmergencyAlert("Self-defense triggered!");
}

// GSM Emergency Alert via SIM800L
void sendEmergencyAlert(String reason) {
  sim800l.println("AT+CMGF=1");
  delay(200);
  sim800l.println("AT+CMGS=\"+918923484333\""); // Replace with emergency number
  delay(200);
  sim800l.print("Alert: " + reason + "\nLocation: https://maps.google.com/?q=28.6139,77.2090"); // Dummy location
  sim800l.write(26);
  delay(1000);
}
