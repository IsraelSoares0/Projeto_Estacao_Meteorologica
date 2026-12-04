#include "globals.hpp"
#include "display.hpp"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include <stdio.h>

namespace Display {

    namespace {
        constexpr uint8_t LCD_COLUNAS = 16;
        constexpr uint8_t LCD_LINHAS  = 2;

        constexpr uint32_t INTERVALO_ATUALIZACAO_MS = 1000;

        // Tempo máximo de espera pelos mutexes
        constexpr uint32_t TIMEOUT_DATA_MS = 100;
        constexpr uint32_t TIMEOUT_I2C_MS  = 200;

        constexpr uint8_t CHAR_GRAU = 0;

        const uint8_t simboloGrau[8] = {
            0b00110,
            0b01001,
            0b01001,
            0b00110,
            0b00000,
            0b00000,
            0b00000,
            0b00000
        };

        LiquidCrystal_I2C lcd(ENDERECO_LCD, LCD_COLUNAS, LCD_LINHAS);

        DataPacket copia;

        // Último texto exibido em cada linha, para só reescrever o que mudou
        char ultimaLinha[LCD_LINHAS][LCD_COLUNAS + 1] = {"", ""};

        /**
         * @brief Invalida o cache das linhas, forçando redesenho completo
         */
        void invalidaCache() {
            for (uint8_t i = 0; i < LCD_LINHAS; i++) {
                ultimaLinha[i][0] = '\0';
            }
        }

        /**
         * @brief Escreve uma linha no LCD apenas se o texto mudou.
         *        Preenche com espaços até 16 colunas (dispensa lcd.clear()).
         *        Deve ser chamada com i2cMutex em posse.
         */
        void escreveLinha(uint8_t linha, const char *texto) {
            char buffer[LCD_COLUNAS + 1];
            snprintf(buffer, sizeof(buffer), "%-16s", texto);

            if (strcmp(buffer, ultimaLinha[linha]) == 0) {
                return;
            }

            lcd.setCursor(0, linha);
            // Imprime caractere a caractere para suportar o char customizado (\0)
            for (uint8_t i = 0; i < LCD_COLUNAS; i++) {
                lcd.write(static_cast<uint8_t>(
                    buffer[i] == '\x01' ? CHAR_GRAU : buffer[i]));
            }

            strcpy(ultimaLinha[linha], buffer);
        }

        /**
         * @brief Monta o texto das duas linhas a partir dos dados atuais
         */
        void formataLinhas(char *linha0, size_t tam0, char *linha1, size_t tam1) {
            if (!copia.valid) {
                snprintf(linha0, tam0, "Aguardando dado");
                snprintf(linha1, tam1, "dos sensores...");
                return;
            }

            const float temperatura = static_cast<float>(copia.temperature);
            const float pressao_hpa = static_cast<float>(copia.pressure_100);

            // '\x01' é um marcador interno substituído pelo símbolo de grau
            // em escreveLinha() (usa-se 0x01 para evitar o caractere nulo em strings C)
            snprintf(linha0, tam0, "Temp: %.1f\x01" "C", temperatura);
            snprintf(linha1, tam1, "Pres: %.0f hPa", pressao_hpa);
        }

        /**
         * @brief Atualiza o conteúdo do display LCD
         */
        void atualizaTela() {
            char linha0[24];
            char linha1[24];
            formataLinhas(linha0, sizeof(linha0), linha1, sizeof(linha1));

            if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(TIMEOUT_I2C_MS)) != pdTRUE) {
                return; // barramento ocupado: tenta de novo no próximo ciclo
            }

            escreveLinha(0, linha0);
            escreveLinha(1, linha1);

            xSemaphoreGive(i2cMutex);
        }

        /**
         * @brief Tarefa principal do módulo DISPLAY
         */
        void taskDisplay(void *pvParameters) {
            (void)pvParameters;

            TickType_t xLastWakeTime = xTaskGetTickCount();
            const TickType_t xFrequency = pdMS_TO_TICKS(INTERVALO_ATUALIZACAO_MS);

            for (;;) {
                // Copia os dados globais de forma segura
                if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(TIMEOUT_DATA_MS)) == pdTRUE) {
                    copia = globalData;
                    xSemaphoreGive(dataMutex);
                    atualizaTela();
                }
                // Se não conseguiu o mutex, mantém o que já está na tela.

                vTaskDelayUntil(&xLastWakeTime, xFrequency);
            }
        }
    }

    void setup() {
        Serial.println("Iniciando modulo de DISPLAY...");

        xSemaphoreTake(i2cMutex, portMAX_DELAY);
        lcd.init();
        lcd.backlight();
        lcd.createChar(CHAR_GRAU, const_cast<uint8_t *>(simboloGrau));
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Estacao");
        lcd.setCursor(0, 1);
        lcd.print("Meteorologica!");
        xSemaphoreGive(i2cMutex);

        vTaskDelay(pdMS_TO_TICKS(1500));

        xSemaphoreTake(i2cMutex, portMAX_DELAY);
        lcd.clear();
        invalidaCache();
        xSemaphoreGive(i2cMutex);
    }

    void startDisplayTask() {
        xTaskCreatePinnedToCore(taskDisplay, "Display", 4096, NULL, 2, NULL, 0);
    }
}