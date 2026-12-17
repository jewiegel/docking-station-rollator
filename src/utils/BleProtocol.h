#ifndef BLE_PROTOCOL_H
#define BLE_PROTOCOL_H

// BLE protocol between the rollator (central) and the chair / charger (peripheral).
// LET OP: dit bestand staat identiek in Slimme-Rollator en in BLE-Peripheral. Pas ze altijd samen aan.

// Custom service with two characteristics
#define BLE_SERVICE_UUID "6f1a0001-3b8e-4c2a-9d5e-7a1b2c3d4e5f"
#define BLE_CHAR_TO_ROLLATOR_UUID "6f1a0002-3b8e-4c2a-9d5e-7a1b2c3d4e5f"   // peripheral -> rollator (read + notify)
#define BLE_CHAR_FROM_ROLLATOR_UUID "6f1a0003-3b8e-4c2a-9d5e-7a1b2c3d4e5f" // rollator -> peripheral (write), nu nog ongebruikt

// Manufacturer data in the advertisement: [0xFF, 0xFF, deviceType, pairingFlag]
#define BLE_MANUFACTURER_ID_LOW 0xFF
#define BLE_MANUFACTURER_ID_HIGH 0xFF
#define BLE_DEVICE_CHAIR 1
#define BLE_DEVICE_CHARGER 2

// Messages: 2 bytes [msgId, value]
#define BLE_MSG_CHAIR_CALL 0x01      // stoel aanroepen (value niet gebruikt)
#define BLE_MSG_PERSON_SEATED 0x02   // persoon zit (value 0 = nee, 1 = ja)
#define BLE_MSG_WANTS_TO_STAND 0x03  // persoon wil opstaan (value niet gebruikt)
#define BLE_MSG_ROLLATOR_FULL 0x10   // rollator is vol (value niet gebruikt)

#endif
