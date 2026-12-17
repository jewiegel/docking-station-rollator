#include "utils/config.h"
#if DEVICE_IS_CHARGER
#include "tasks/ChargerTask.h"
#include "tasks/BleServerTask.h"

// ---------- Berichten naar de rollator ----------
// Geeft false terug als de rollator niet verbonden is.
static bool bleSendRollatorFull() { return bleSend(BLE_MSG_ROLLATOR_FULL, 0); } // "rollator is vol"

const int POGO_PIN_1 = 15;
const int POGO_PIN_2 = 16;
const int POGO_PIN_3 = 17;
const int POGO_PIN_4 = 18;

static void chargerTask(void* parameter) {
    bool lastPairButton = false;
    bool lastFull = false;
    bool RolAanwezig = false;
    bool Bluetooth = false;
    int InfraSensor = 0;
    int wachten = 0; 

    // infinite loop from freertos task.
    // alles wat hierbinnen gebeurd wordt altijd uitgevoerd, zolang de ESP aan staat.
    for (;;) {
        RolAanwezig = false;
        Bluetooth = false;
        wachten = 0;
        InfraSensor = analogRead(5);
        digitalWrite(41, LOW); //MOSFET Schakelaar.

        Serial.println(InfraSensor);

        if (InfraSensor > 250) { 
            Serial.println("HIGH");
            wachten = 1;
        }

        while (wachten > 0 && wachten < 200) { //checken of de rollator aan het opladen is
            InfraSensor = analogRead(5);
            bool PogoPins1State =  digitalRead(POGO_PIN_1); //Pogo pin Output
            bool pogoPin2State =  digitalRead(POGO_PIN_2);
            bool PogoPin3State =  digitalRead(POGO_PIN_3);
            bool PogoPin4State =  digitalRead(POGO_PIN_4);

            if(PogoPins1State == HIGH && pogoPin2State == HIGH && PogoPin3State == HIGH && PogoPin4State == HIGH) { 
            RolAanwezig = true;
            wachten = 0; //Wachten op 0 voor de volgende while loop
            break; //break de while loop
            }  
            Serial.println(InfraSensor);

            vTaskDelay(pdMS_TO_TICKS(200));                  //Vervangen voor speciale delay
            wachten = wachten + 1;
            if (InfraSensor < 250) { //rollator is weg gehaald
            RolAanwezig = false;
            wachten = 0;
            Serial.println("Rollator is weg gehaald");
            }
        }
        if (wachten == 200) {
            Serial.println("Wachten is voorbij");
            wachten = 0;
        }
        
        while (RolAanwezig == true) { 
            digitalWrite(41, HIGH);
            InfraSensor = analogRead(5);

            if (InfraSensor < 250) {               //checken of de rollator er nog is
            RolAanwezig = false;
            Serial.println("Rollator is weg gehaald");
            }
            else if (analogRead(4) < 2000) {   //checken of de accu vol is
            Serial.println("Accu is vol");
            RolAanwezig = false;
            Bluetooth = true;
            }
        }
        
        if (Bluetooth == true) { //Bluetooth module om verbinding te maken met de rollator
            Serial.println("Bluetooth is aan");
            
        // // *********** Pairen met de rollator *********
        // // BOOT-knop indrukken == pairing-venster 30 s open (LED knippert blauw).
        // // Houd daarna het linker handvat van de rollator 3 s vast. Hier kun je ook een andere knop of voorwaarde kiezen.
        // bool pairButton = (digitalRead(PAIRING_BUTTON_PIN) == LOW);
        // if (pairButton && !lastPairButton) {
        //     bleStartPairing();
        // }
        // lastPairButton = pairButton;

        // *********** VOORBEELD met testknop (pin in config.h) *********
        // Vervang de knop straks door de echte meting van de lader.
        // bool full = (digitalRead(CHARGER_FULL_BUTTON_PIN) == LOW);

        // // knop ingedrukt (opgaande flank) == één bericht
        // if (full && !lastFull) {
            bleSendRollatorFull();
            Serial.println("Bericht naar de rollator: rollator is vol");
        // }
        // lastFull = full;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void initChargerTask() {
    pinMode(PAIRING_BUTTON_PIN, INPUT_PULLUP);
    pinMode(CHARGER_FULL_BUTTON_PIN, INPUT_PULLUP);
    
    pinMode(5, INPUT); //infrarood sensor
    pinMode(15, INPUT); //POGO 1 
    pinMode(16, INPUT); //POGO 2
    pinMode(17, INPUT); //POGO 3
    pinMode(18, INPUT); //POGO 4

    pinMode(41, OUTPUT); //MOSFET schakelaar

    xTaskCreatePinnedToCore(chargerTask, "ChargerTask", 4096, NULL, 1, NULL, 1);}
#endif
