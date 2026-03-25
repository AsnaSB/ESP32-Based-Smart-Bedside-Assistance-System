#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "YOUR_WIFI";
const char* password = "WIFI_PSWD";

const char* apiKey = "API_KEY";          // Your CircuitDigest API key
const char* templateID = "103";              
const char* mobileNumber = " 91XXXXXXXXXX";   

#define JOY_X   34
#define JOY_Y   35
#define JOY_SW  32

#define TRIG_PIN 5
#define ECHO_PIN 18
#define BUZZER   27

WebServer server(80);

String lastAlert = "None";
bool smsLock = false;

void sendSMS(String alertType);
long getDistance();
void beepBuzzer(int count);

void setup() {
  Serial.begin(115200);

  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(BUZZER, LOW);
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi Connected");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", []() {
    String html = "<html><body><h2>Patient Assistance System</h2>";
    html += "<p><b>Last Alert:</b> " + lastAlert + "</p>";
    html += "</body></html>";
    server.send(200, "text/html", html);
  });

  server.begin();
  Serial.println("🌐 Web Server Started");
}

void loop() {
  server.handleClient();

  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);
  int swVal = digitalRead(JOY_SW);

  if (!smsLock) {
    if (yVal > 3800) {
      lastAlert = "FOOD REQUEST";
      Serial.println("🍽 Food Request");
      beepBuzzer(2);
      sendSMS("FOOD REQUEST");
    }
    else if (yVal < 800) {
      lastAlert = "WASHROOM ASSISTANCE";
      Serial.println("🚻 Washroom Assistance");
      beepBuzzer(3);
      sendSMS("WASHROOM ASSISTANCE");
    }
    else if (xVal > 3800) {
      lastAlert = "NURSE CALL";
      Serial.println("🩺 Nurse Call");
      beepBuzzer(4);
      sendSMS("NURSE CALL");
    }
    else if (swVal == LOW) {
      lastAlert = "EMERGENCY ALERT";
      Serial.println("🚨 Emergency Alert");
      beepBuzzer(6);
      sendSMS("EMERGENCY ALERT");
    }
  }
  long distance = getDistance();
  if (distance > 0 && distance < 20 && !smsLock) {
    lastAlert = "PATIENT MOVEMENT";
    Serial.println("⚠ Patient movement detected");
    beepBuzzer(5);
    sendSMS("PATIENT MOVEMENT");
  }

  delay(600);
}
void beepBuzzer(int count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
    delay(150);
  }
}
long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  return duration * 0.034 / 2;
}

void sendSMS(String alertType) {
  smsLock = true;

  WiFiClient client;

  if (!client.connect("www.circuitdigest.cloud", 80)) {
    Serial.println("❌ SMS Server Connection Failed");
    smsLock = false;
    return;
  }

  String payload = "{";
  payload += "\"mobiles\":\"" + String(mobileNumber) + "\",";
  payload += "\"var1\":\"PATIENT ALERT\",";
  payload += "\"var2\":\"" + alertType + "\"";
  payload += "}";

  client.println("POST /send_sms?ID=" + String(templateID) + " HTTP/1.1");
  client.println("Host: www.circuitdigest.cloud");
  client.println("Authorization: " + String(apiKey));
  client.println("Content-Type: application/json");
  client.println("Content-Length: " + String(payload.length()));
  client.println();
  client.println(payload);

  Serial.println("📡 SMS request sent...");

  unsigned long timeout = millis();
  while (!client.available()) {
    if (millis() - timeout > 8000) {
      Serial.println("❌ SMS response timeout");
      client.stop();
      smsLock = false;
      return;
    }
  }

  Serial.println("📨 SMS Server Response:");
  while (client.available()) {
    String line = client.readStringUntil('\n');
    Serial.println(line);
  }

  client.stop();
  delay(5000);  
  smsLock = false;
}
