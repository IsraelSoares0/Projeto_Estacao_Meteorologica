#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_BMP280.h>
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
    // float humidity = 0.0f;
};

/**
 * INICIALIZACAO DE OBJETOS
 */

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_BMP280 bmp;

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

    delay(5000);
}