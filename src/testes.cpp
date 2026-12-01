#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/**
 * ESTRUTURA DE DADOS
 */

struct DataPacket {
    uint32_t timestamp_ms = 0;
    
    float pressure_100 = 0.0f;
    float temperature = 0.0f;
    float humidity = 0.0f;
};

/**
 * INICIALIZACAO DE OBJETOS
 */

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_BME280 bme;

DataPacket pacote;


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
 * @note  Não temos mecanismos de calibracao nessa funcao.
 */
void coletarDados() {
    pacote.timestamp_ms = millis();

    pacote.pressure_100 = bme.readPressure() / 100.0f;
    pacote.temperature  = bme.readTemperature();
    pacote.humidity     = bme.readHumidity();
}

/**
 * @brief Imprime os dados no terminal de forma simples.
 */
void imprimirDados() {
    Serial.printf("===== DADOS DA COLETA =====\n");

    Serial.printf("  - Tempo        |  %lu ms\n"  ,    pacote.timestamp_ms);
    Serial.printf("  - Pressao      |  %.2f hPa\n",    pacote.pressure_100);
    Serial.printf("  - Temperatura  |  %.2f ºC\n" ,    pacote.temperature);
    Serial.printf("  - Umidade      |  %.2f %%\n" ,    pacote.humidity);

    Serial.printf("\n\n");
}

/**
 * SETUP E LOOP
 */

void setup() {
    Serial.begin(115200);
    delay(30);

    Serial.println("\n\n");

    Serial.println("CODIGO DE TESTES DE HARDWARE");

    // Inicializacao do display LCD
    inicializarLCD();

    // Inicializacao do BME 280
    if (!bme.begin(0x76)) {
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

    delay(5000);
}