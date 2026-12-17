#include "utils/config.h"
#if DEVICE_IS_CHAIR
#include "tasks/ChairTask.h"
#include "tasks/BleServerTask.h"

// ---------- Berichten naar de rollator ----------
// Deze functies kun je overal in deze task gebruiken. Ze geven false terug als de rollator niet verbonden is.
static bool bleSendCall() { return bleSend(BLE_MSG_CHAIR_CALL, 0); }                       // "stoel aanroepen"
static bool bleSendPersonSeated(bool seated) { return bleSend(BLE_MSG_PERSON_SEATED, seated ? 1 : 0); } // "persoon zit"
static bool bleSendWantsToStand() { return bleSend(BLE_MSG_WANTS_TO_STAND, 0); }          // "persoon wil opstaan"

static void chairTask(void* parameter) {
    bool lastPairButton = false;
    bool lastCall = false;
    bool lastStand = false;
    bool lastSeated = false;

    // infinite loop from freertos task.
    // alles wat hierbinnen gebeurd wordt altijd uitgevoerd, zolang de ESP aan staat.
    for (;;) {
        // *********** Pairen met de rollator *********
        // BOOT-knop indrukken == pairing-venster 30 s open (LED knippert blauw).
        // Houd daarna het linker handvat van de rollator 3 s vast. Hier kun je ook een andere knop of voorwaarde kiezen.
        bool pairButton = (digitalRead(PAIRING_BUTTON_PIN) == LOW);
        if (pairButton && !lastPairButton) {
            bleStartPairing();
        }
        lastPairButton = pairButton;

        // *********** VOORBEELD met testknoppen (pinnen in config.h) *********
        // Vervang de knoppen straks door de echte sensoren / logica van de stoel.
        bool call = (digitalRead(CHAIR_CALL_BUTTON_PIN) == LOW);
        bool stand = (digitalRead(CHAIR_STAND_BUTTON_PIN) == LOW);
        bool seated = (digitalRead(CHAIR_SEAT_SWITCH_PIN) == LOW);

        // knop ingedrukt (opgaande flank) == één bericht
        if (call && !lastCall) {
            bleSendCall();
        }
        if (stand && !lastStand) {
            bleSendWantsToStand();
        }
        // status: alleen versturen als die verandert (de rollator leest hem zelf opnieuw na verbinden)
        if (seated != lastSeated) {
            bleSendPersonSeated(seated);
        }

        lastCall = call;
        lastStand = stand;
        lastSeated = seated;

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void initChairTask() {
    pinMode(PAIRING_BUTTON_PIN, INPUT_PULLUP);
    pinMode(CHAIR_CALL_BUTTON_PIN, INPUT_PULLUP);
    pinMode(CHAIR_STAND_BUTTON_PIN, INPUT_PULLUP);
    pinMode(CHAIR_SEAT_SWITCH_PIN, INPUT_PULLUP);
    xTaskCreatePinnedToCore(chairTask, "ChairTask", 4096, NULL, 1, NULL, 1);
}
#endif
