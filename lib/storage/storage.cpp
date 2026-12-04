#include "globals.hpp"
#include "storage.hpp"
#include <SPI.h>
#include <SPIMemory.h>

namespace Storage {

    namespace {
        #define W25_SECTOR_SIZE 4096UL

        SPIFlash flash(FLASH_CS_PIN);
        uint32_t logAddress = 0;
        uint32_t flashSize = 0;

        DataPacket localData;

        
        /**
         * @brief Verifica se o setor atual está vazio
         */
        bool flashIsBlank(uint32_t addr, size_t len) {
            uint8_t buf[32];
            while (len > 0) {
                size_t chunk = (len > sizeof(buf)) ? sizeof(buf) : len;
                if (!flash.readByteArray(addr, buf, chunk)) return false;
                for (size_t i = 0; i < chunk; i++) {
                    if (buf[i] != 0xFF) return false;
                }
                addr += chunk;
                len  -= chunk;
            }
            return true;
        }


        /**
         * @brief Salva o pacote atual na flash W25Qxx em logAddress.
         *        Se a regiao de destino ja tiver dados (!= 0xFF), o setor correspondente
         *        e apagado antes da escrita. Depois a escrita e verificada por leitura.
         */
        void saveData() {
            xSemaphoreTake(dataMutex, portMAX_DELAY);
            localData = globalData;
            xSemaphoreGive(dataMutex);
        
            const uint32_t len = sizeof(DataPacket);
        
            // Chegou ao fim da memoria: volta ao inicio
            if (logAddress + len > flashSize) {
                logAddress = 0;
            }
        
            // 1) Verifica, setor por setor, se a regiao de destino ja contem dados
            uint32_t addr = logAddress;
            uint32_t end  = logAddress + len;
            while (addr < end) {
                uint32_t sectorEnd = (addr & ~(W25_SECTOR_SIZE - 1)) + W25_SECTOR_SIZE;
                uint32_t partEnd   = (sectorEnd < end) ? sectorEnd : end;
        
                if (!flashIsBlank(addr, partEnd - addr)) {
                    Serial.printf("Regiao 0x%06lX ocupada. Apagando setor...\n", (unsigned long)addr);
                    if (!flash.eraseSector(addr)) {
                        Serial.println("Erro ao apagar setor.");
                        return;
                    }
                }
                addr = partEnd;
            }
        
            // 2) Escreve o pacote
            if (!flash.writeByteArray(logAddress, (uint8_t*)&localData, len)) {
                Serial.println("Erro ao escrever na flash.");
                return;
            }
        
            // 3) Verificacao extra por leitura
            DataPacket check;
            if (!flash.readByteArray(logAddress, (uint8_t*)&check, len) ||
                memcmp(&check, &localData, len) != 0) {
                Serial.println("Erro: verificacao da gravacao falhou.");
                return;
            }
        
            Serial.printf("Pacote salvo na flash em 0x%06lX (%lu bytes)\n",
                        (unsigned long)logAddress, (unsigned long)len);
            logAddress += len;
        }


        /**
         * @brief Tarefa de storage do RTOS
         */
        void storageTask(void *pvParameters) {
            for (;;) {
                saveData();

                vTaskDelay(pdMS_TO_TICKS(3000));
            }
        }


    }


    bool setup() {
        Serial.println("Iniciando modulo de STORAGE...");

        SPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN, FLASH_CS_PIN);

        if (!flash.begin()) {
                return false;
            }

        flashSize = flash.getCapacity();
        Serial.printf("Flash JEDEC ID: 0x%06lX\n", (unsigned long)flash.getJEDECID());
        Serial.printf("Flash detectada: %lu KB\n", (unsigned long)(flashSize / 1024UL));

        return flashSize > 0;
    }

    void startStorageTask() {
        xTaskCreatePinnedToCore(storageTask, "Storage", 4096, NULL, 2, NULL, 0);
    }
}