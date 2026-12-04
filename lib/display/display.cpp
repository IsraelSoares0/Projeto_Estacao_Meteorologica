#include "globals.hpp"
#include "display.hpp"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

namespace Display {

    namespace {
        LiquidCrystal_I2C lcd(ENDERECO_LCD, 16, 2);
        const int total_paginas = 2;

        uint8_t pagina_atual = 0;

        DataPacket copia;

        /**
         * @brief Atualiza a pagina do display lcd
         */
        void atualizaPagina() {
            if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(200)) != pdTRUE) {
                return;
            }

            lcd.clear();
            if (!copia.valid) {
                lcd.setCursor(0, 0);
                lcd.print("Aguardando dado");
                xSemaphoreGive(i2cMutex);
                return;
            }

            if (pagina_atual == 0) {
                lcd.setCursor(0,0);
                lcd.print("Pressao Atm:");
                lcd.setCursor(0,1);
                lcd.print(copia.pressure_100);
            } else if (pagina_atual == 1) {
                lcd.setCursor(0,0);
                lcd.print("Temperatura:");
                lcd.setCursor(0,1);
                lcd.print(copia.temperature);
            }

            xSemaphoreGive(i2cMutex);
        }
    
        /**
         * @brief Tarefa principal do modulo DISPLAY
         */
        void taskDisplay(void *pvParameters) {
            (void)pvParameters;

            // Captura o instante inicial em ticks para trocar de página em intervalo regular
            TickType_t xLastWakeTime = xTaskGetTickCount();

            // Converte o tempo de exibição de cada página (em ms) para ticks do FreeRTOS
            const TickType_t xFrequency = pdMS_TO_TICKS(INTERVALO_PAGINA);

            for (;;) {
                bool tem_copia = false;

                // Tenta obter dataMutex por até 100 ms para copiar os dados atuais com segurança
                if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                    copia = globalData;
                    tem_copia = true;
                
                    xSemaphoreGive(dataMutex);
                }

                // Atualiza o LCD fora da seção crítica de dataMutex e avança para a próxima página
                if (tem_copia) {
                    atualizaPagina();
                    pagina_atual = (pagina_atual + 1) % total_paginas;
                }

                // Aguarda até o próximo instante programado para atualizar o display
                vTaskDelayUntil(&xLastWakeTime, xFrequency);
            }
        }
    }

    void setup() {
        Serial.println("Iniciando modulo de DISPLAY...");

        xSemaphoreTake(i2cMutex, portMAX_DELAY);
        lcd.init();

        lcd.backlight();
        lcd.setCursor(0,0);
        lcd.print("Estacao");
        lcd.setCursor(0,1);
        lcd.print("Meteorologica!");

        xSemaphoreGive(i2cMutex);
    }

    void startDisplayTask() {
        xTaskCreatePinnedToCore(taskDisplay, "Display", 4096, NULL, 2, NULL, 0);
    }
}