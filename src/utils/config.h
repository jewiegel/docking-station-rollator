#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include "utils/BleProtocol.h"

// ---------- Device type: zet er precies één op 1 ----------
#define DEVICE_IS_CHAIR 0   // 1 == deze ESP is de stoel (Thijs)
#define DEVICE_IS_CHARGER 1 // 1 == deze ESP is de lader (Gian)

#if DEVICE_IS_CHAIR && DEVICE_IS_CHARGER
#error "DEVICE_IS_CHAIR en DEVICE_IS_CHARGER staan allebei op 1, zet er maar één aan"
#elif DEVICE_IS_CHAIR
#define BLE_THIS_DEVICE BLE_DEVICE_CHAIR
#define DEVICE_NAME "Rollator-Stoel"
#elif DEVICE_IS_CHARGER
#define BLE_THIS_DEVICE BLE_DEVICE_CHARGER
#define DEVICE_NAME "Rollator-Lader"
#else
#error "Zet DEVICE_IS_CHAIR of DEVICE_IS_CHARGER op 1"
#endif

// ---------- Pins (ESP32-S3 DevKitC) ----------
#define PAIRING_BUTTON_PIN 0 // BOOT button on the DevKitC, active low
#define STATUS_LED_PIN 48 // RGB LED on the DevKitC: GPIO48 (v1.0) or GPIO38 (v1.1), see the print on the board

// Test buttons for the examples (to GND, internal pull-up)
#define CHAIR_CALL_BUTTON_PIN 4    // stoel aanroepen
#define CHAIR_SEAT_SWITCH_PIN 5    // persoon zit (switch closed == seated)
#define CHAIR_STAND_BUTTON_PIN 6   // persoon wil opstaan
#define CHARGER_FULL_BUTTON_PIN 4  // rollator is vol

// ---------- BLE ----------
#define BLE_PAIR_WINDOW_MS 30000 // pairing window after pressing the pairing button

// ---------- Debug ----------
#ifndef ENABLE_BLE_LOGS
#define ENABLE_BLE_LOGS 1
#endif

#if ENABLE_BLE_LOGS
#define BLE_LOG_PRINTLN(...) Serial.println(__VA_ARGS__)
#define BLE_LOG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
#define BLE_LOG_PRINTLN(...) do {} while(0)
#define BLE_LOG_PRINTF(...) do {} while(0)
#endif

#endif
