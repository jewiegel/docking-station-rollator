#include "tasks/BleServerTask.h"
#include "utils/config.h"
#include <NimBLEDevice.h>

static NimBLEServer* s_server = nullptr;
static NimBLECharacteristic* s_toRollator = nullptr;
static volatile bool s_connected = false;
static volatile bool s_pairing = false;
static uint32_t s_pairingStartMs = 0;

static void setStatusLed(uint8_t r, uint8_t g, uint8_t b) {
    neopixelWrite(STATUS_LED_PIN, r, g, b);
}

// Advertisement: our service + [0xFF, 0xFF, deviceType, pairingFlag]
// Only advertise while not connected (there is always only one rollator)
static void updateAdvertising() {
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->stop();
    adv->reset();
    adv->addServiceUUID(BLE_SERVICE_UUID);
    std::vector<uint8_t> data = {BLE_MANUFACTURER_ID_LOW, BLE_MANUFACTURER_ID_HIGH, BLE_THIS_DEVICE, (uint8_t)(s_pairing ? 1 : 0)};
    adv->setManufacturerData(data);
    if (!s_connected) {
        adv->start();
    }
}

static void stopPairing() {
    s_pairing = false;
    updateAdvertising();
    BLE_LOG_PRINTLN("[BLE] Pairing window closed");
}

// Open (or restart) the pairing window, called from ChairTask / ChargerTask
void bleStartPairing() {
    if (!s_server) return;
    s_pairing = true;
    s_pairingStartMs = millis();
    // drop the current rollator so we advertise again and a (new) rollator can pair
    if (s_server->getConnectedCount() > 0) {
        for (uint16_t handle : s_server->getPeerDevices()) {
            s_server->disconnect(handle);
        }
    }
    updateAdvertising();
    BLE_LOG_PRINTLN("[BLE] Pairing window open: hold the left grip of the rollator for 3 s");
}

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* server, NimBLEConnInfo& connInfo) override {
        // outside the pairing window only the paired rollator may connect
        if (!s_pairing && !NimBLEDevice::isBonded(connInfo.getAddress())) {
            BLE_LOG_PRINTF("[BLE] Refused unknown device %s\n", connInfo.getAddress().toString().c_str());
            server->disconnect(connInfo);
            return;
        }
        BLE_LOG_PRINTF("[BLE] Connected: %s\n", connInfo.getAddress().toString().c_str());
    }

    void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
        if (!connInfo.isEncrypted()) {
            BLE_LOG_PRINTLN("[BLE] Encryption failed, disconnecting");
            s_server->disconnect(connInfo);
            return;
        }
        if (s_pairing) {
            // new rollator paired: forget all other rollators
            for (int i = NimBLEDevice::getNumBonds() - 1; i >= 0; i--) {
                NimBLEAddress bonded = NimBLEDevice::getBondedAddress(i);
                if (bonded != connInfo.getIdAddress()) {
                    NimBLEDevice::deleteBond(bonded);
                }
            }
            s_pairing = false;
            BLE_LOG_PRINTLN("[BLE] Paired with the rollator");
        }
        s_connected = true;
        BLE_LOG_PRINTLN("[BLE] Rollator connected and encrypted");
    }

    void onDisconnect(NimBLEServer* server, NimBLEConnInfo& connInfo, int reason) override {
        s_connected = false;
        BLE_LOG_PRINTF("[BLE] Disconnected (reason %d)\n", reason);
        updateAdvertising();
    }

    // Just Works pairing: accept
    void onConfirmPassKey(NimBLEConnInfo& connInfo, uint32_t pin) override {
        NimBLEDevice::injectConfirmPasskey(connInfo, true);
    }
};

static void bleServerTask(void* parameter) {
    for (;;) {
        if (s_pairing && millis() - s_pairingStartMs > BLE_PAIR_WINDOW_MS) {
            stopPairing();
        }

        // status LED: blue blink == pairing, green == connected, dim red == waiting for the rollator
        if (s_pairing) {
            bool on = ((millis() / 150) % 2) == 0;
            setStatusLed(0, 0, on ? 40 : 0);
        } else if (s_connected) {
            setStatusLed(0, 40, 0);
        } else {
            setStatusLed(10, 0, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void initBleServerTask() {
    NimBLEDevice::init(DEVICE_NAME);
    NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC); // fixed address, the rollator stores it
    NimBLEDevice::setSecurityAuth(true, false, false); // bonding, Just Works (same as the rollator)

    
    static std::string BLE_Name = NimBLEDevice::getAddress().toString().c_str();
    Serial.printf("[BLE] Eigen MAC: %s\n", BLE_Name.c_str());
    s_server = NimBLEDevice::createServer();
    s_server->setCallbacks(new ServerCallbacks());

    NimBLEService* service = s_server->createService(BLE_SERVICE_UUID);
    // peripheral -> rollator, only readable after encryption (paired)
    s_toRollator = service->createCharacteristic(BLE_CHAR_TO_ROLLATOR_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::NOTIFY);
    uint8_t initial[2] = {0, 0};
    s_toRollator->setValue(initial, 2);
    // rollator -> peripheral, not used yet
    service->createCharacteristic(BLE_CHAR_FROM_ROLLATOR_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC);
    s_server->start(); // also starts the service

    updateAdvertising();
    BLE_LOG_PRINTF("[BLE] %s advertising, address %s\n", DEVICE_NAME, NimBLEDevice::getAddress().toString().c_str());

    xTaskCreatePinnedToCore(bleServerTask, "BleServer", 4096, NULL, 1, NULL, 0);
}

bool bleIsConnected() { return s_connected; }

bool bleSend(uint8_t msgId, uint8_t value) {
    uint8_t data[2] = {msgId, value};
    // a status (person seated) stays as value, so the rollator reads it again after a reconnect
    if (msgId == BLE_MSG_PERSON_SEATED) {
        s_toRollator->setValue(data, 2);
    }
    if (!s_connected) {
        return false;
    }
    BLE_LOG_PRINTF("[BLE] Send 0x%02X value %u\n", msgId, value);
    return s_toRollator->notify(data, 2);
}
