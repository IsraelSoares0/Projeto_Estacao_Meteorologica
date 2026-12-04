#include <Arduino.h>
#include <Wire.h>

#include "globals.hpp"
#include "acquisition.hpp"
#include "display.hpp"
#include "storage.hpp"

DataPacket globalData;

SemaphoreHandle_t dataMutex = NULL;
SemaphoreHandle_t i2cMutex  = NULL;

/**
 * SETUP E MAIN
 */

void setup() {
    Serial.begin(115200);
    delay(100);

    Serial.println("---- ##### ----");
    Wire.begin(PIN_SDA,PIN_SCL);

    // --- Cria os primitivos do RTOS ---
    dataMutex = xSemaphoreCreateMutex();
    i2cMutex  = xSemaphoreCreateMutex();
    if (dataMutex == NULL || i2cMutex == NULL) {
        Serial.println("Erro ao criar mutex");
        while (1) { delay(1000); } // Trava a execução para indicar a falha
    }

    Display::setup();

    if (!Acquisition::setup()) {
        Serial.println("Falha no setup de ACQUISITION");
        while (1) { delay(1000); }
    }

    if (!Storage::setup()) {
        Serial.println("Falha no setup de STORAGE");
        while (1) { delay(1000); }
    }

    Display::startDisplayTask();
    Acquisition::startAcquisitionTask();
    Storage::startStorageTask();
}

void loop() {}
