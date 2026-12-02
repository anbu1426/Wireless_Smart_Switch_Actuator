// ------------------PumpSmart Firmware------------------

// ESSENTIAL IMPORTS

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h> // For the local web server
#include <Preferences.h> // NVS Flash storage
#include <time.h> // Internet time(NTP) fetchs the correct time via WiFi
#include <ESP32Servo.h> // Servo motor control
// #include <Firebase_ESP_Client.h> // Firebase realtime database
// #include <addons/TokenHelper.h> // Firebase auth tokens
// #include <addons/RTDBHelper.h> // Firebase RTDB helpers(RTDB - Firebas realtime database)
#include <ArduinoJson.h> // Parse JSON from the app


// DEFINING THE PINS - only few and fixed values are going to be used

#define SERVO_PIN 13 // SG90 orange wire
#define SOUND_PIN 34 // LM393 D0 PIN
#define LED_PIN 2 // Battery indicator LED
#define BATTERY_PIN 35 // Battery voltage divider

 
// SERVO MOTOR'S POSITION

#define SWITCH_ON_ANGLE 90
#define SWITCH_OFF_ANGLE 0


// Alarm must ring this must time to confirm that it is not false alarm

#define MIN_ALARM_MS 2000


// SoftAP hotspot and password(only used when logged-in first time)

#define SETUP_SSID "PumpSmart-Setup"
#define SETUP_PASS "pumpsmart123"

// ------------------------------------------------------


// GLOBAL OBJECTS

Preferences prefs; // NVS flash read/write (or) just a file handling thing
WebServer server(80); // HTTP server on the port 80 for provisioning
Servo myServo; // Servo Motor
// FirebaseData fbData; // Firebase response holder
// FirebaseAuth fbAuth; // Firebase authentication
// FirebaseConfig fbConfig; // Firebase configuration 


// CREDENTIALS - loaded from NVS at boot

String wifiName = "";
String wifiPass = "";
String fbApiKey = "";
String dbUrl = "";
String homeId = "";
String deviceEmail = "";
String devicePass = "";


// STATE VARIABLES

bool provisioned = false; // To check whether the device is provisioned or not
bool pumpIsOn = false;
bool taskDone = false;
bool alarmDetected = false;
unsigned long alarmStart = 0;
unsigned long lastScheduleFetch = 0;
unsigned long lastHeartbeat = 0;


// SCHEDULE - fetched from Firebase every minute

int schedOnHour = 5, schedOnMin = 0;
int schedOffHour = 7, schedOffMin = 0;

// ------------------------------------------------------

// Including the .h files we wrote the imp codes in...
#include <credentials.h>
#include <provisioning.h>
#include <firebase_handler.h>
#include <pump_controller.h>

// SETUP - runs once when the power is turned on
void setup(){
  Serial.begin(115200);
  pinMode(SOUND_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  myServo.attach(SERVO_PIN);
  myServo.write(SWITCH_OFF_ANGLE); // Safe default

  Serial.println("\n========PumpSmart Booting========");

  // Trying to load credentials from NVS Flash
  bool hasCredentials = loadCredentials();

  if(!hasCredentials){
    // First time boot - so turn on provisioning mode
    // This functions never returns(loops until reboot i.e., the setup is success)
    startProvisioningMode();
  }

  // Credentials Found
  // ------------------Normal Mode------------------
  Serial.println("Credentials found. Connecting to WiFi: " + wifiName);

  WiFi.begin(wifiName.c_str(), wifiPass.c_str());
  int tries = 0;
  while(WiFi.status() != WL_CONNECTED && tries<30){
    delay(500);
    Serial.println(".");
    tries++;
  }

// ------------------------------------------------------------------------
  // WL_IDLE_STATUS      = 0  -> WiFi is doing nothing
  // WL_NO_SSID_AVAIL    = 1  -> WiFi name not found nearby
  // WL_SCAN_COMPLETED   = 2  -> finished scanning networks
  // WL_CONNECTED        = 3  -> successfully connected!
  // WL_CONNECT_FAILED   = 4  -> wrong password or failed
  // WL_CONNECTION_LOST  = 5  -> was connected but lost it
  //WL_DISCONNECTED     = 6  -> not connected
  // So WL_CONNECTED is just a named status code for the WiFi status i.e., WiFi.status == 3 is equivalent to the one wirtten above and below..
// ------------------------------------------------------------------------

  if(WiFi.status() != WL_CONNECTED){
    Serial.println("WiFi failed! Check credentials.");
    // Blink the LED fast to indicate the error
    for(int i=0; i<20; i++){
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
    ESP.restart(); // Reboot and try again
    return;
  }

  Serial.println("WiFi connected! IP: " + WiFi.localIP().toString());
  WiFi.setTxPower(WIFI_POWER_8_5dBm); // ADD THIS — reduces WiFi power draw
  configTime(19800, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  Serial.println("Waiting for NTP time sync...");
  struct tm timeinfo;
  while(!getLocalTime(&timeinfo)){
    Serial.println("Waiting...");
    delay(1000);
  }
  Serial.println("Time synced!");

  connectFirebase();
  delay(3000); // Wait for Firebase to be fully ready
  fetchSchedule();
  backupCredsToFirebase();
  updateStatus(false, false);

  // Steady LED for 1 second
  digitalWrite(LED_PIN, HIGH);
  delay(1000);
  digitalWrite(LED_PIN, LOW);
  Serial.println("PumpSmart is ready! Home: "+homeId);
}

// LOOP - runs forever in normal mode
void loop(){
  // Lightweight heartbeat every 30 seconds — just last_seen
  if(millis() - lastHeartbeat > 30000){
    struct tm t;
    getLocalTime(&t);
    int ts = (int)mktime(&t);
    writeToFirebase("homes/" + homeId + "/status/last_seen", String(ts));
    lastHeartbeat = millis();
  }

  // Full status update every 5 minutes
  if(millis() - lastScheduleFetch > 300000){
    updateStatus(pumpIsOn, false);
    fetchSchedule();
    lastScheduleFetch = millis();
  }

  struct tm t;
  if(!getLocalTime(&t)){
    delay(1000);
    return;
  }
  int hour = t.tm_hour, minute = t.tm_min;

  // Turn ON at scheduled time
  if(hour == schedOnHour && minute == schedOnMin && !pumpIsOn){
    pressSwitchOn();
    updateStatus(true, false);
    logEvent("Pump ON");
  }

  // Listen for alarm when pump is ON
  if(pumpIsOn){
    checkAlarm();
  }

  // Force OFF at scheduled time
  if(hour == schedOffHour && minute == schedOffMin && pumpIsOn){
    pressSwitchOff();
    updateStatus(false, false);
    logEvent("Force OFF");
  }

  // Midnight reset
  if(hour == 0 && minute == 0){
    taskDone = false;
    alarmDetected = false;
    Serial.println("Midnight reset.");
  }

  delay(1000);
}