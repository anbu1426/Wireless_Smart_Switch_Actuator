# Wireless_Smart_Switch_Actuator
#  Wireless Smart Switch Actuator (Non-Invasive Home Automation)

A compact, wireless **mechanical switch-actuating device** designed to physically toggle standard household wall switches remotely—upgrading existing appliances into smart devices without altering internal electrical wiring or opening switchboards.

## Problem Statement
Retrofitting standard Indian household switchboards with smart relays requires cutting into live AC wiring, hiring electricians, and risking safety or warranty issues in rented or existing homes.

## The Solution
Instead of modifying live electrical circuits, this project uses an **external mechanical servo-actuator linkage** mounted directly over the existing switch plate:

1. **Non-Invasive Mechanical Actuation:** A high-torque micro-servo motor coupled with a custom linkage arm physically presses the rocker switch to toggle lights and appliances ON or OFF.
2. **Wireless Control:** Controlled via an **ESP32 / microcontroller** over Wi-Fi/Bluetooth, allowing instant remote toggling from a smartphone interface without needing line-of-sight.
3. **Zero High-Voltage Exposure:** Operates entirely on low-voltage DC power (5V), keeping all electronics completely isolated from 230V AC household wiring.

## Key Highlights
* **100% Safe & Reversible:** Installs externally with zero rewiring or electrical hazards.
* **Assistive Accessibility:** Designed for everyday convenience and effortless remote control for family members.
* **Low-Cost Build:** Built using off-the-shelf microcontrollers and micro-servos at a fraction of commercial smart-switch costs.

## Tech Stack
* **Hardware:** ESP32 / Microcontroller, SG90/MG90S Servo Motor, 5V DC Power Supply, Custom Mechanical Linkage.
* **Firmware:** C++ (Arduino IDE), PWM Servo Angle Calibration, Wireless Trigger Control.
