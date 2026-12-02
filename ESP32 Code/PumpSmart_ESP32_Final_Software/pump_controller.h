// Functions for the servo motor and the sound sensor is here

#ifndef PUMP_CONTROLLER_H
#define PUMP_CONTROLLER_H

// Press switch on
void pressSwitchOn(){
  myServo.write(SWITCH_ON_ANGLE);
  delay(500);
  pumpIsOn = true;
  Serial.println("Servo -> Switch ON");
}

// Press switch off
void pressSwitchOff(){
  myServo.write(SWITCH_OFF_ANGLE);
  delay(500);
  pumpIsOn = false;
  taskDone = true; 
  Serial.println("Servo -> Switch OFF");
}

// Listen to the alarm
void checkAlarm(){
  int sound = digitalRead(SOUND_PIN);

  if(sound == HIGH){
    if(!alarmDetected){
      // First moment we hear the sound
      alarmStart = millis();
      alarmDetected = true;
      Serial.println("Sound detected - confirming....");
    }else if(millis() - alarmStart >= MIN_ALARM_MS){
      // If it is still ringing more than 2 seconds - then confirmed that alarm rise is not a fake one
      Serial.println("ALARM CONFIRMED! Tank is full.");
      pressSwitchOff();
      updateStatus(false, true);
      logEvent("Tank Full - Pump OFF automatically.");
    }
  }else{
    // Sound stopped -> false trigger, reset
    if(alarmDetected){
      alarmDetected = false;
      Serial.println("False trigger - resetting.");
    }
  }
}

// Checking battery and blinking LED
void checkBattery(){
  int raw = analogRead(BATTERY_PIN);
  float v = raw * (3.3/4095.0) * 2.0;
  Serial.println("Raw: " + String(raw) + " Voltage: " + String(v));
  int pct = constrain(map((int)(v*100), 300, 420, 0, 100), 0, 100);
  Serial.println("Battery %: " + String(pct));


  if(pct<20){
    // Low battery -> fast blinking
    for(int i = 0; i<5; i++){
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
  }else{
    // Good -> steady glow
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
  }
}

#endif