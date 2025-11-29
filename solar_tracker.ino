#include <WiFi.h>
#include <Firebase_ESP_Client.h>
// Your Firebase credentials
#define WIFI_SSID      "Solar Tracker"
#define WIFI_PASSWORD  "12345678"
#define API_KEY        "AIzaSyCNpfgPg2VXeklqPLxU1vYMjTvVXoblvS8"        // Firebase Web API key
#define DATABASE_URL   "https://g-assistant-1827e-default-rtdb.firebaseio.com/"        // Realtime Database URL

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;

// ---------- Your original solar tracker code ----------
#include <ESP32Servo.h>

#define A_LEFT   34
#define A_RIGHT  35
#define A_SOLAR  36
#define SERVO_PIN 23

Servo myservo;

int currentAngle = 90;
int solarValue = 0;
float solarVoltage = 0;

void setup() {
  Serial.begin(115200);

  // ---- WiFi Connection ----
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(400);
  }
  Serial.println();
  Serial.println("Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // ---- Firebase Setup ----
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase sign-up OK");
    signupOK = true;
  } else {
    Serial.printf("Firebase sign-up failed: %s\n",
                  config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // ---- Servo Setup ----
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  myservo.setPeriodHertz(50);
  myservo.attach(SERVO_PIN, 500, 2400);
  myservo.write(currentAngle);
}

void loop() {
  // Read sensors
  int leftVal  = analogRead(A_LEFT);
  int rightVal = analogRead(A_RIGHT);
  solarValue   = analogRead(A_SOLAR);

  // Convert solar ADC → real voltage
  solarVoltage = (solarValue / 4095.0) * 3.3;

  // Light difference logic
  int leftLight  = 4095 - leftVal;
  int rightLight = 4095 - rightVal;

  int diff = leftLight - rightLight;

  currentAngle = map(diff, -2000, 2000, 45, 135);
  currentAngle = constrain(currentAngle, 45, 135);

  myservo.write(currentAngle);

  // ---- Upload to Firebase ----
  if (Firebase.ready() && signupOK) {

    // Upload servo angle
    if (Firebase.RTDB.setInt(&fbdo,
        "/solar_tracker/servo_angle",
        currentAngle)) {
      Serial.println("Servo angle updated");
    } else {
      Serial.println(fbdo.errorReason());
    }

    // Upload solar voltage
    if (Firebase.RTDB.setFloat(&fbdo,
        "/solar_tracker/solar_voltage",
        solarVoltage)) {
      Serial.println("Solar voltage updated");
    } else {
      Serial.println(fbdo.errorReason());
    }
  }

  // Debug
  Serial.print("Angle: ");
  Serial.print(currentAngle);
  Serial.print(" | Solar: ");
  Serial.print(solarVoltage);
  Serial.println(" V");

  delay(200); // adjust upload rate
}
