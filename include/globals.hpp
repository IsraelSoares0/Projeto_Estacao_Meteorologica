#ifndef GLOBALS_HPP
#define GLOBALS_HPP

#include <Arduino.h>

/**=========================================
 * == CONFIGURACAO DE HARDWARE
 * ========================================= */

// --- Barramento I2C ESP32 ---
#define PIN_SDA 21
#define PIN_SCL 22

// --- Barramento SPI ESP32 (VSPI) ---
#define SPI_MOSI_PIN 23
#define SPI_MISO_PIN 19
#define SPI_SCK_PIN  18
#define FLASH_CS_PIN 5

#define ENDERECO_LCD 0x27
#define ENDERECO_BMP 0x76

#define INTERVALO_COLETA 2000
#define INTERVALO_PAGINA 4500


/**=========================================
 * == ESTRUTURA DO PACOTE DE DADOS
 * ========================================= */
struct DataPacket {
    uint32_t timestamp_ms = 0;

    float pressure_100 = 0.0f;
    float temperature = 0.0f;
    bool valid = false;
};


/**=========================================
 * == VARIAVEIS EXTERNAS
 * ========================================= */

extern SemaphoreHandle_t dataMutex;
extern SemaphoreHandle_t i2cMutex;

extern DataPacket globalData;


#endif