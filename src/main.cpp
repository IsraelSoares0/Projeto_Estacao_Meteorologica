#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/**
 * CONFIGURAÇÃO DOS PINOS
 */

#define PIN_SDA 21
#define PIN_SCL 22

#define ENDERECO_LCD 0x27
#define ENDERECO_BME 0x76

#define INTERVALO_COLETA 2000
#define INTERVALO_PAGINA 4500

int pagina_atual = 0;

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

LiquidCrystal_I2C lcd(ENDERECO_LCD, 16, 2);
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

    Serial.println("LCD ok!");
    delay(2000);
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

void atualizaPagina() {
    lcd.clear();
    if (pagina_atual == 0) {
        lcd.setCursor(0,0);
        lcd.print("Pressao Atm:");
        lcd.setCursor(0,1);
        lcd.print(pacote.pressure_100);
    } else if (pagina_atual == 1) {
        lcd.setCursor(0,0);
        lcd.print("Temperatura:");
        lcd.setCursor(0,1);
        lcd.print(pacote.temperature);
    } else if (pagina_atual == 2) {
        lcd.setCursor(0,0);
        lcd.print("Umidade:");
        lcd.setCursor(0,1);
        lcd.print(pacote.humidity);
    }
}


void setup() {
    Serial.begin(115200);
    delay(100);

    Serial.println("----#####----");
    Wire.begin(PIN_SDA,PIN_SCL);

    // Inicializacao do display LCD
    inicializarLCD();

    // Inicializacao do BME 280
    if (!bme.begin(ENDERECO_BME) {
        Serial.println("Erro ao inicializar BME280. Verifique fiacao e endereco I2C.");
        while (1){delay(1000);}
    }

    Serial.println("SETUP FINALIZADO...");
    Serial.println("INICIANDO COLETAS DO SENSOR...");
}

void loop() {

    coletarDados();

    atualizaPagina();

    pagina_atual++;
    if (pagina_atual > 2) { pagina_atual = 0; }

    delay(INTERVALO_PAGINA);

}
