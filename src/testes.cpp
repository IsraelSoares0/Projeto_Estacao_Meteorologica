#include <Arduino.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <SPI.h>
#include <SPIMemory.h>
#include <LiquidCrystal_I2C.h>

/**
 * ESTRUTURA DE DADOS
 */

struct DataPacket {
    uint32_t timestamp_ms = 0;
    
    float pressure_100 = 0.0f;
    float temperature = 0.0f;
    // float humidity = 0.0f;
};

// ---- INICIALIZACAO DE OBJETOS ---

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_BMP280 bmp;

DataPacket pacote;

// --- Barramento SPI ESP32 (VSPI) ---
#define SPI_MOSI_PIN 23
#define SPI_MISO_PIN 19
#define SPI_SCK_PIN  18
#define FLASH_CS_PIN 5

uint32_t logAddress = 0;


/**
 * FUNCOES AUXILIARES
 */

/**
 * @brief Inicializa o display LCD e imprime nele uma mensagem simples.
 */
void inicializarLCD() {
    Serial.println("Inicializando display LCD...");

    lcd.init();

    lcd.backlight();
    lcd.setCursor(0,0);
    lcd.print("Estacao");
    lcd.setCursor(0,1);
    lcd.print("Meteorologica!");

    Serial.println("Inicializacao finalizada.");
}


/**
 * @brief Realiza uma coleta simples de dados do BME 280 e armaneza os dados em uma struct.
 */
void coletarDados() {
    pacote.timestamp_ms = millis();

    pacote.pressure_100 = bmp.readPressure() / 100.0f;
    pacote.temperature  = bmp.readTemperature();
    // pacote.humidity     = bme.readHumidity();
}


/**
 * @brief Imprime os dados no terminal de forma simples.
 */
void imprimirDados() {
    Serial.printf("===== DADOS DA COLETA =====\n");

    Serial.printf("  - Tempo        |  %lu ms\n"  ,    pacote.timestamp_ms);
    Serial.printf("  - Pressao      |  %.2f hPa\n",    pacote.pressure_100);
    Serial.printf("  - Temperatura  |  %.2f ºC\n" ,    pacote.temperature);
    // Serial.printf("  - Umidade      |  %.2f %%\n" ,    pacote.humidity);

    Serial.printf("\n\n");
}


void scannerI2C() {
    byte error, address;
    int nDevices;

    Serial.println("Scanning...");

    nDevices = 0;
    for(address = 1; address < 127; address++ ) 
    {
        // The i2c_scanner uses the return value of
        // the Write.endTransmisstion to see if
        // a device did acknowledge to the address.
        Wire.beginTransmission(address);
        error = Wire.endTransmission();

        if (error == 0)
        {
        Serial.print("I2C device found at address 0x");
        if (address<16) 
            Serial.print("0");
        Serial.print(address,HEX);
        Serial.println("  !");

        nDevices++;
        }
        else if (error==4) 
        {
        Serial.print("Unknown error at address 0x");
        if (address<16) 
            Serial.print("0");
        Serial.println(address,HEX);
        }    
    }
    if (nDevices == 0)
        Serial.println("No I2C devices found\n");
    else
        Serial.println("done\n");
}

/**
 * MEMORIA FLASH W25Qxx (biblioteca SPIMemory)
 */

#define W25_SECTOR_SIZE  4096UL

SPIFlash flash(FLASH_CS_PIN);   // usa o objeto SPI padrao (VSPI no ESP32)
uint32_t flashSize = 0;         // preenchido em flashInit()

/** Retorna true se todos os bytes de [addr, addr+len) valem 0xFF (apagado). */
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


/** Inicializa SPI e a flash. Retorna false se a flash nao responder. */
bool flashInit() {
    SPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN, FLASH_CS_PIN);

    if (!flash.begin()) {
        return false;
    }

    flashSize = flash.getCapacity();
    Serial.printf("Flash JEDEC ID: 0x%06lX\n", (unsigned long)flash.getJEDECID());
    Serial.printf("Flash detectada: %lu KB\n", (unsigned long)(flashSize / 1024UL));

    return flashSize > 0;
}


/**
 * @brief Salva o pacote atual na flash W25Qxx em logAddress.
 *        Se a regiao de destino ja tiver dados (!= 0xFF), o setor correspondente
 *        e apagado antes da escrita. Depois a escrita e verificada por leitura.
 */
void saveData() {
    DataPacket localData;
    localData = pacote;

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
 * SETUP E LOOP
 */

void setup() {
    Wire.begin();

    Serial.begin(115200);
    while (!Serial);


    Serial.println("\n\n");

    Serial.println("CODIGO DE TESTES DE HARDWARE");

    scannerI2C();

    // Inicializacao do display LCD
    inicializarLCD();

    // Inicializacao da memoria flash W25Qxx
    if (!flashInit()) {
        Serial.println("Erro ao inicializar flash W25Qxx. Verifique fiacao SPI e CS.");
        while (1);
    }

    // Inicializacao do BME 280
    if (!bmp.begin(0x76)) {
        Serial.println("Erro ao inicializar BME280. Verifique fiacao e endereco I2C.");
        while (1);
    }

    Serial.println("SETUP FINALIZADO...");
    Serial.println("INICIANDO COLETAS DO SENSOR...");
}


void loop() {
    // Coleta de dados
    coletarDados();

    // Imprimir dados
    imprimirDados();

    // Salvar na flash
    saveData();

    delay(5000);
}