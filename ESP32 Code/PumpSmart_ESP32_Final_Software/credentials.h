  // Like all functions related to NVS Flash Memory is available here
  // Setting up the NVS read and write functions

  #ifndef CREDENTIALS_H
  #define CREDENTIALS_H
  // Loading functions this loads the NVS flash memory
  bool loadCredentials(){
    prefs.begin("pumpsmart", true); // true -> read-only mode i.e., opening a new file thats stores all the credentials

    provisioned = prefs.getBool("provisioned", false);
    if(!provisioned){
      prefs.end();
      return false; // This indicates that setup is not done yet - so go to SoftAP mode, so we closed the file in the above line
    }

    // Loading all the saved values 
    wifiName = prefs.getString("wifi_name", ""); // Gets the value in the wifi_name if that var is not there, then returns empty string to the wifiName var
    wifiPass = prefs.getString("wifi_pass", "");
    fbApiKey = prefs.getString("fb_api_key", "");
    dbUrl = prefs.getString("db_url", "");
    homeId = prefs.getString("home_id", "");
    deviceEmail = prefs.getString("device_email", "");
    devicePass = prefs.getString("device_pass", "");

    prefs.end();

    Serial.println("Credentials loaded from flash.");
    Serial.println("Wifi: "+ wifiName);
    Serial.println("Home: "+ homeId);
    return true;
  }

  // Saving the credentials(called after app sending the config)
  void saveCredentials(String wName, String wPass, String apiKey, String url, String hId, String dEmail, String dPass){
    prefs.begin("pumpsmart", false); // false -> read-write mode

    prefs.putString("wifi_name", wName); // putString is used for writing in the file
    prefs.putString("wifi_pass", wPass);
    prefs.putString("fb_api_key", apiKey);
    prefs.putString("db_url", url);
    prefs.putString("home_id", hId);
    prefs.putString("device_email", dEmail);
    prefs.putString("device_pass", dPass);
    prefs.putBool("provisioned", true); // Marks the setup as complete

    prefs.end();
    Serial.println("Credentials saved to flash.");
  }

  #endif
















