/*
 * BLE-Peripheral - ESP32 in the chair or the charger of the Slimme Rollator
 * Choose chair or charger in src/utils/config.h (DEVICE_IS_CHAIR / DEVICE_IS_CHARGER)
 */
#include <Arduino.h>
#include "utils/config.h"
#include "tasks/BleServerTask.h"
#include "tasks/ChairTask.h"
#include "tasks/ChargerTask.h"

void setup() {
  Serial.begin(115200);
  Serial.printf("\n%s starting\n", DEVICE_NAME);

  initBleServerTask();

#if DEVICE_IS_CHAIR
  initChairTask();
#elif DEVICE_IS_CHARGER
  initChargerTask();
#endif
}

void loop() {
  vTaskDelete(NULL);
}
