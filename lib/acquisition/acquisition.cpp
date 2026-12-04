#include "globals.hpp"
#include "acquisition.hpp"
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>

namespace Acquisition {
    namespace {
        Adafruit_BMP280 bmp;
        DataPacket leitura;

        /**
         * @brief Realiza a coleta dos dados
         */
        void coletarDados() {
            leitura.timestamp_ms = millis();

            if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
                leitura.pressure_100 = bmp.readPressure() / 100.0f;
                leitura.temperature  = bmp.readTemperature();
                xSemaphoreGive(i2cMutex);
            } else {
                return;
            }

            leitura.valid = !isnan(leitura.pressure_100) && !isnan(leitura.temperature);

            if (leitura.valid && xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                globalData = leitura;
                xSemaphoreGive(dataMutex);
            }
        }

        /**
         * @brief Tarefa principal do modulo ACQUISITION
         */
        void taskColetaDados(void *pvParameters) {
            (void)pvParameters;

            // Captura do instante inicial em ticks para manter a periodicidade exata
            TickType_t xLastWakeTime = xTaskGetTickCount();

            // Converte o intervalo de coleta (em ms) para ticks do FreeRTOS
            const TickType_t xFrequency = pdMS_TO_TICKS(INTERVALO_COLETA);

            for (;;) {
                // Lê o sensor no I2C (sob i2cMutex) e atualiza a struct global pacote (sob dataMutex)
                coletarDados();

                // Bloqueia a task até o próximo múltiplo exato de xFrequency a partir de xLastWakeTime
                vTaskDelayUntil(&xLastWakeTime, xFrequency);
            }
        }
    }

    bool setup() {
        Serial.println("Iniciando modulo de ACQUISITION...");

        xSemaphoreTake(i2cMutex, portMAX_DELAY);
        if (!bmp.begin(ENDERECO_BMP)) {
            xSemaphoreGive(i2cMutex);
            return false;
        }
        xSemaphoreGive(i2cMutex);

        return true;
    }

    void startAcquisitionTask() {
        xTaskCreatePinnedToCore(taskColetaDados, "Dados", 4096, NULL, 4, NULL, 1);
    }
}