// Functions for the hotspot and http server
// So basically does is acts as a hotspot to which the phone gets connected and then mini-server is started through which the apps sends the POST request to the server wiht JSON 

#ifndef PROVISIONING_H
#define PROVISIONING_H
// Handles the /configure POST request from the PumpSmart App
// This function runs when the app sends the wifi details to ESP32
void handleConfigure(){
  Serial.println("Configure request received!");
  Serial.println("Body: " + server.arg("plain"));
  // Checks request has body or not
  if(!server.hasArg("plain")){
    server.send(400, "application/json",
                "{\"status\":\"error\",\"msg\":\"No body sent\"}");
    return; 
  }

// ---------------------------------------------------------------------------------------------------------------------

   // server.arg -> gets the raw JSON text from the request body
   // server.hasArg -> checks whether the request has body (or) not
   // deserializeJSON -> parses/breaks the JSON text and fills the doc has key value pairs(like json.loads() in Python)

// ---------------------------------------------------------------------------------------------------------------------

  // Parse JSON body sent by the Flutter app
  JsonDocument doc; // Think this of like python dictionary of max storing capacity of 512 bytes
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if(err){
    server.send(400, "application/json",
                "{\"status\":\"error\",\"msg\":\"Bad JSON\"}");
    return;
  }

  // Extracting each field from JSON
  String wName = doc["wifi_name"] | ""; // | "" is fallback operator used in ArduinoIDE like if that wifi_name does not exist the var will be setted to empty string
  String wPass = doc["wifi_pass"] | "";
  String apiKey = doc["fb_api_key"] | "";
  String url = doc["db_url"] | "";
  String hId = doc["home_id"] | "";
  String dEmail = doc["device_email"] | "";
  String dPass = doc["device_pass"] | "";

  // Checking all fields are present / not
  if(wName.isEmpty() || wPass.isEmpty() || apiKey.isEmpty() || url.isEmpty() 
    || hId.isEmpty()){
    server.send(400, "application/json",
                "{\"status\":\"error\",\"msg\":\"Missing fields\"}");
    return;
    }

  // Saving everything to NVS Flash
  saveCredentials(wName, wPass, apiKey, url, hId, dEmail, dPass);

  // Telling the app it worked
  server.send(200, "application/json",
              "{\"status\":\"ok\",\"msg\":\"Saved! Rebooting...\"}");

  Serial.println("Config received from app. Rebooting in 2 seconds...");
  delay(2000);
  ESP.restart(); // Rebooted to normal mode
}

// Start SoftAP + web-server for the first time
void startProvisioningMode(){
  Serial.println("=========Setup Mode=========");
  Serial.println("No credentials found in the Flash");
  Serial.println("Starting WiFi hotspot: " + String(SETUP_SSID));
  Serial.println("Connect your phone to '"+ String(SETUP_SSID) +"'");
  Serial.println("Then open PumpSmart app to complete setup.");

  // ESP32 starts as a WiFi access point(ESP32 stops being a WiFi client and becomes router so you can see the name in WiFi list in the phone)
  WiFi.softAP(SETUP_SSID, SETUP_PASS);
  Serial.println("Hotspot IP: "+ WiFi.softAPIP().toString()); // This returns the IP of the wifi router/hotspot

  // Registering the URL handler
  server.on("/configure", HTTP_POST, handleConfigure); // Tells the server when u receive POST request at the /configure call the fn called handleConfigure

  // This registers a route /ping for the get requests. The apps first sends request to this route and checks whether the device is reachable or not
  server.on("/ping", HTTP_GET, [](){
    server.send(200, "application/json",
                "{\"status\":\"ready\",\"device\":\"PumpSmart\"}");
  });

  server.begin();
  Serial.println("Web server started.Waiting for the App.");

  //  Infinite loop until the reboot
  // This is infinite loop a special purpose this loop checks whether the phone has send HTTP request if yes then it run handleConfig (or) ping and there the ESP reboots and the loop will never run again.
  // If no then it returns to loop checking for the request every 10 millisecond so that the ESP does not overheat while checking.

  // =====================================================================================================================
  /* DETAILED VIEW
  Why an infinite loop here? Because Arduino's normal loop() function hasn't started yet — we're still inside setup(). 
  We need to stay here processing HTTP requests until the app sends config and ESP.restart() is called. After restart, 
  this function never runs again.
  */
  // =====================================================================================================================

  while(true){
    server.handleClient(); // Processes the incoming HTTP requests
    delay(10);
  }
}

#endif