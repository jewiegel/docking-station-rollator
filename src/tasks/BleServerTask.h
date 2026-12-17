#ifndef BLE_SERVER_TASK_H
#define BLE_SERVER_TASK_H

#include <Arduino.h>

// BleServerTask: all BLE logic of the chair / charger.
// - always advertises while not connected, so the rollator connects automatically
// - bleStartPairing() opens a pairing window of 30 s: only then a new rollator may pair
//   (the previous rollator is forgotten, there is always only one paired rollator)
//   ChairTask / ChargerTask call it when the pairing button (BOOT) is pressed
// - outside the pairing window only the paired rollator may connect
// - status LED: blue blink == pairing, green == connected, dim red == waiting for the rollator
void initBleServerTask();

void bleStartPairing(); // open the pairing window (BLE_PAIR_WINDOW_MS), the LED blinks blue

bool bleIsConnected();

// Send a message to the rollator: msgId from BleProtocol.h, value 0..255
// Returns false when the rollator is not connected (the message is then lost)
bool bleSend(uint8_t msgId, uint8_t value);

#endif
