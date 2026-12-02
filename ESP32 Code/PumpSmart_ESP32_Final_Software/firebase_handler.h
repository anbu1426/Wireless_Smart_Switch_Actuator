// // Functions related to FireBase
// // What FireBase does?
// // ESP32 <---> x <---> App the firebase is the intermiadate ESP32 <--> FireBase <--> Phone

// #ifndef FIREBASE_HANDLER_H
// #define FIREBASE_HANDLER_H
// // Connecting to FireBase using the credentials from NVS
// void connectFirebase(){
//   fbConfig.api_key = fbApiKey.c_str(); // Converts the string to *char
//   fbConfig.database_url = dbUrl.c_str();
//   fbAuth.user.email = deviceEmail.c_str();
//   fbAuth.user.password = devicePass.c_str();
//   fbConfig.token_status_callback = tokenStatusCallback; // This handles the renewal of the token as the firebase token expires each hour

//   fbConfig.signer.tokens.legacy_token = "";
//   Firebase.begin(&fbConfig, &fbAuth);
//   Firebase.reconnectWiFi(true);
//   fbConfig.cert.data = NULL;
//   Serial.println("Firebase connected. Home: "+homeId);
// }

// // Called every 60 seconds from loop(). Reads the latest ON/OFF schedule from Firebase so app changes take effect quickly.
// void fetchSchedule(){
//   String path = "homes/" + homeId + "/schedule";
//   // Line 1: Go to Firebase box, collect value, put in bag. Did it work?
//   // Line 2: Yes it worked — open bag, take out integer, store in schedOnHour
//   if(Firebase.RTDB.getInt(&fbData, path + "/on_hour")) // fbData is the bag where the getInt collector collects the data from the given path and stores in the database/bag
//     schedOnHour = fbData.intData(); // intData allows us to open the integer compartment of the bag 
//   if(Firebase.RTDB.getInt(&fbData, path + "/on_minute"))
//     schedOnMin = fbData.intData();
//   if(Firebase.RTDB.getInt(&fbData, path + "/off_hour"))
//     schedOffHour = fbData.intData();
//   if(Firebase.RTDB.getInt(&fbData, path + "/off_minute"))
//     schedOffMin = fbData.intData(); 
// }

// // Writing the pump status back to firebase(app reads this live)
// // What this does is read the battery -> convert to real voltage -> map 3.5 to 4.2 volts ranges from 0 to 100% -> never go below below 0 or above 100%.
// void updateStatus(bool pumpOn, bool tankFull){
//   if(!Firebase.ready()) {
//     Serial.println("Firebase not ready, skipping updateStatus");
//     return;
//   }
  
//   String base = "homes/" + homeId + "/status";
  
//   Firebase.RTDB.setBool(&fbData, base + "/pump_on", pumpOn);
//   delay(100);
//   Firebase.RTDB.setBool(&fbData, base + "/tank_full", tankFull);
//   delay(100);
  
//   int raw = analogRead(BATTERY_PIN);
//   float v = raw * (3.3/4095.0) * 2.0;
//   int pct = constrain(map((int)(v*100), 350, 420, 0, 100), 0, 100);
//   Firebase.RTDB.setInt(&fbData, base + "/battery_pct", pct);
//   delay(100);
  
//   struct tm t; 
//   getLocalTime(&t);
//   int ts = (int)mktime(&t);
//   Serial.println("Setting last_seen to: " + String(ts));
//   bool result = Firebase.RTDB.setInt(&fbData, "homes/home_001/status/last_seen", ts);
//   Serial.println("last_seen write: " + String(result ? "SUCCESS" : "FAILED"));
//   if(!result) Serial.println(fbData.errorReason());
// }

// // Write a history log entry
// void logEvent(String eventText){
//   struct tm t; getLocalTime(&t);
//   char ts[20]; strftime(ts, sizeof(ts), "%Y-%m-%d %H-%M", &t); // Going the store at ts of size 20 in the given format taking the time from 't'.
//   String base = "homes/" + homeId + "/status";
//   Serial.println("Writing to: " + base);
//   FirebaseJson json;
//   json.set("event", eventText);
//   json.set("time", String(ts));
//   Firebase.RTDB.setJSON(&fbData, base + "/log_" + String(millis()), &json); // millis() returns the milliseconds since the ESP32 booted.
// }

// // Also backup credentials to Firebase (so app can see the device is registered)
// void backupCredsToFirebase(){
//   String path = "homes/" + homeId + "/device";
//   Firebase.RTDB.setString(&fbData, path + "/status", "online");
//   Firebase.RTDB.setString(&fbData, path + "/firmware", "v3.0");
//   Firebase.RTDB.setString(&fbData, path + "/wifi_name", wifiName);
//   // Note -> We shouldn't backup the wifi password in the firebase for the security reasons.
//   Serial.println("Device registered in Firebase.");
// }

// #endif


#ifndef FIREBASE_HANDLER_H
#define FIREBASE_HANDLER_H

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

String firebaseToken = "";

String getFirebaseToken(){
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure();
  
  String url = "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=" + fbApiKey;
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.useHTTP10(true);
  
  String body = "{\"email\":\"" + deviceEmail + "\",\"password\":\"" + devicePass + "\",\"returnSecureToken\":true}";
  int code = http.POST(body);
  Serial.println("Auth code: " + String(code));
  
  if(code == 200){
    WiFiClient* stream = http.getStreamPtr();
    String all = "";
    unsigned long t = millis();
    while(millis() - t < 8000){
      while(stream->available()){
        all += (char)stream->read();
      }
      delay(10);
    }
    Serial.println("Total bytes: " + String(all.length()));
    int idx = all.indexOf("idToken");
    Serial.println("idToken at: " + String(idx));
    if(idx >= 0){
      int start = all.indexOf("\"", idx + 9) + 1;
      int end = all.indexOf("\"", start);
      firebaseToken = all.substring(start, end);
      Serial.println("Token length: " + String(firebaseToken.length()));
    }
  }
  http.end();
  return firebaseToken;
}

bool writeToFirebase(String path, String value, bool isString = false){
  if(firebaseToken.isEmpty()) getFirebaseToken();
  
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure();
  
  String url = dbUrl + "/" + path + ".json?auth=" + firebaseToken;
  Serial.println("URL: " + url.substring(0, 80));
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.useHTTP10(true);  // ADD THIS
  
  String body = isString ? "\"" + value + "\"" : value;
  int code = http.PUT(body);
  http.end();
  return code == 200;
}

void connectFirebase(){
  getFirebaseToken();
  Serial.println("Firebase connected. Home: " + homeId);
}

void fetchSchedule(){
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure();
  
  String url = dbUrl + "/homes/" + homeId + "/schedule.json?auth=" + firebaseToken;
  http.begin(client, url);
  int code = http.GET();
  
  if(code == 200){
    String response = http.getString();
    // Parse manually
    int idx;
    idx = response.indexOf("\"on_hour\":"); 
    if(idx >= 0) schedOnHour = response.substring(idx+10, response.indexOf(",", idx+10)).toInt();
    idx = response.indexOf("\"on_minute\":");
    if(idx >= 0) schedOnMin = response.substring(idx+12, response.indexOf(",", idx+12)).toInt();
    idx = response.indexOf("\"off_hour\":");
    if(idx >= 0) schedOffHour = response.substring(idx+11, response.indexOf(",", idx+11)).toInt();
    idx = response.indexOf("\"off_minute\":");
    if(idx >= 0) schedOffMin = response.substring(idx+13, response.indexOf("}", idx+13)).toInt();
    Serial.println("Schedule fetched!");
  }
  http.end();
}

// void updateStatus(bool pumpOn, bool tankFull){
//   String base = "homes/" + homeId + "/status";
  
//   writeToFirebase(base + "/pump_on", pumpOn ? "true" : "false");
//   writeToFirebase(base + "/tank_full", tankFull ? "true" : "false");
  
//   int raw = analogRead(BATTERY_PIN);
//   float v = raw * (3.3/4095.0) * 2.0;
//   int pct = constrain(map((int)(v*100), 350, 420, 0, 100), 0, 100);
//   writeToFirebase(base + "/battery_pct", String(pct));

//   writeToFirebase(base + "/debug_raw", String(raw));
//   writeToFirebase(base + "/debug_voltage", String(v));
  
//   struct tm t;
//   getLocalTime(&t);
//   int ts = (int)mktime(&t);
//   HTTPClient httpTest;
//   WiFiClientSecure clientTest;
//   clientTest.setInsecure();
//   String testUrl = dbUrl + "/homes/" + homeId + "/status/last_seen.json?auth=" + firebaseToken;
//   Serial.println("URL: " + testUrl);
//   httpTest.begin(clientTest, testUrl);
//   httpTest.addHeader("Content-Type", "application/json");
//   int testCode = httpTest.PUT(String(ts));
//   Serial.println("HTTP code: " + String(testCode));
//   Serial.println("Response: " + httpTest.getString());
//   httpTest.end();
//   Serial.println("last_seen: " + String(ts));
// }

void updateStatus(bool pumpOn, bool tankFull){
  String base = "homes/" + homeId + "/status";
  String results = "";

  results += writeToFirebase(base + "/pump_on", pumpOn ? "true" : "false") ? "1" : "0";
  results += writeToFirebase(base + "/tank_full", tankFull ? "true" : "false") ? "1" : "0";

  int raw = analogRead(BATTERY_PIN);
  float v = raw * (3.3/4095.0) * 2.0;
  Serial.println("Raw: " + String(raw) + " Voltage: " + String(v));
  int pct = constrain(map((int)(v*100), 300, 420, 0, 100), 0, 100);
  Serial.println("Battery %: " + String(pct));
  results += writeToFirebase(base + "/battery_pct", String(pct)) ? "1" : "0";
  results += writeToFirebase(base + "/debug_raw", String(raw)) ? "1" : "0";
  results += writeToFirebase(base + "/debug_voltage", String(v)) ? "1" : "0";

  // Free heap at this point — helps confirm memory exhaustion theory
  writeToFirebase(base + "/debug_write_results", results, true);
  writeToFirebase(base + "/debug_free_heap", String(ESP.getFreeHeap()));

  struct tm t;
  getLocalTime(&t);
  int ts = (int)mktime(&t);
  HTTPClient httpTest;
  WiFiClientSecure clientTest;
  clientTest.setInsecure();
  String testUrl = dbUrl + "/homes/" + homeId + "/status/last_seen.json?auth=" + firebaseToken;
  httpTest.begin(clientTest, testUrl);
  httpTest.addHeader("Content-Type", "application/json");
  httpTest.PUT(String(ts));
  httpTest.end();
}


void logEvent(String eventText){
  struct tm t; getLocalTime(&t);
  char ts[20]; strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M", &t);
  // Use timestamp as key for proper sorting
  char key[20]; strftime(key, sizeof(key), "%Y%m%d%H%M%S", &t);
  String path = "homes/" + homeId + "/history/" + String(key);
  String value = "{\"event\":\"" + eventText + "\",\"time\":\"" + String(ts) + "\"}";
  
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure();
  
  String url = dbUrl + "/" + path + ".json?auth=" + firebaseToken;
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.useHTTP10(true);
  http.PUT(value);
  http.end();
}

void backupCredsToFirebase(){
  String base = "homes/" + homeId + "/device";
  writeToFirebase(base + "/status", "online", true);
  writeToFirebase(base + "/firmware", "v3.0", true);
  writeToFirebase(base + "/wifi_name", wifiName, true);
  Serial.println("Device registered in Firebase.");
}

#endif