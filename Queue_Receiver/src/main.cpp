#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// #define WIFI_SSID "Xiaomi_630E"
// #define WIFI_PASSWORD "10151924"
// #define WIFI_SSID "laptop555"
// #define WIFI_PASSWORD "14789632"
#define WIFI_SSID "5555"
#define WIFI_PASSWORD "1357802468"

#define API_KEY "AIzaSyALqz9VvGSZjYEapWvRWmRBUjrv1bPU2zY"
#define DATABASE_URL "https://iot-queue-calling-default-rtdb.asia-southeast1.firebasedatabase.app" 


// #define DEVICE_PATH "/devices/device_1/call_status"
// #define DEVICE_ROOT "/devices/device_1"

#define DEVICE_PATH "/devices/device_2/call_status"
#define DEVICE_ROOT "/devices/device_2"

// กำหนดขาอุปกรณ์
#define BUZZER_PIN 18  
#define LED_PIN 4
// --------------------------------------------------------------
// ตัวแปรสำหรับ Firebase
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
FirebaseData fbdoSend;

bool signupOK = false;
unsigned long previousMillis = 0;
const long interval = 500; 
bool outputState = LOW;
bool isCalling = false; 


void streamCallback(FirebaseStream data) {
  if (data.dataType() == "string") {
    String status = data.stringData();
    Serial.println("📨 รับคำสั่ง: " + status);
    
    if (status == "calling") {
      isCalling = true; 
      Firebase.RTDB.setString(&fbdoSend, String(DEVICE_ROOT) + "/response", "ringing");
      Serial.println("🔔 เริ่มเรียก - ส่ง response: ringing");
    } else {
      isCalling = false; 
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_PIN, LOW);
      Firebase.RTDB.setString(&fbdoSend, String(DEVICE_ROOT) + "/response", "stopped");
      Serial.println("⏹️ หยุดเรียก - ส่ง response: stopped");
    }
  }
}
void streamTimeoutCallback(bool timeout) {
  if (timeout) Serial.println("Stream timeout, resuming...");
}
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); 
  digitalWrite(LED_PIN, LOW);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  // เชื่อมต่อ Wi-Fi
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());

  // ตั้งค่า Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // สมัครใช้งานแบบ Anonymous (ไม่ต้องใช้ Email/Pass)
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("ok");
    signupOK = true;
  } else {
    Serial.printf("%s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config,&auth);
  Firebase.reconnectWiFi(true);
if (Firebase.RTDB.beginStream(&fbdo, DEVICE_PATH)) {
      // ถ้าเชื่อมต่อสำเร็จ -> ตั้งค่า Callback เลย
      Firebase.RTDB.setStreamCallback(&fbdo, streamCallback, streamTimeoutCallback);
      Serial.println(" Stream Ready & Callback Set!");
  } else {
    
      Serial.printf(" Stream begin error: %s\n", fbdo.errorReason().c_str());
  }
Firebase.RTDB.setString(&fbdoSend, String(DEVICE_ROOT) + "/response", "stopped");
  Firebase.RTDB.setBool(&fbdoSend, String(DEVICE_ROOT) + "/is_online", true);
  Firebase.RTDB.setTimestamp(&fbdoSend, String(DEVICE_ROOT) + "/last_seen");
}




void loop() {

  if (isCalling) {
   
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis; 

     
      if (outputState == LOW) {
        outputState = HIGH;
      } else {
        outputState = LOW;
      }
      digitalWrite(BUZZER_PIN, outputState);
      
      digitalWrite(LED_PIN, outputState);
    }
  }else {
   
  
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
    
   
    outputState = LOW; 
  }

    static unsigned long lastHeartbeat = 0;
  if (millis() - lastHeartbeat > 10000) {
    Firebase.RTDB.setTimestamp(&fbdoSend, String(DEVICE_ROOT) + "/last_seen");
    lastHeartbeat = millis();
  }


}