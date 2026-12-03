#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_BMP280.h>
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
    //float humidity = 0.0f;
    bool valid = false;
};

/**
 * INICIALIZACAO DE OBJETOS
 */

LiquidCrystal_I2C lcd(ENDERECO_LCD, 16, 2);
Adafruit_BMP280 bme;

DataPacket pacote;

SemaphoreHandle_t dataMutex = NULL;
SemaphoreHandle_t i2cMutex  = NULL;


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
    DataPacket leitura;
    leitura.timestamp_ms = millis();

    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        leitura.pressure_100 = bme.readPressure() / 100.0f;
        leitura.temperature  = bme.readTemperature();
        // leitura.humidity  = bme.readHumidity();
        xSemaphoreGive(i2cMutex);
    } else {
        return;
    }

    leitura.valid = !isnan(leitura.pressure_100) && !isnan(leitura.temperature);

    if (leitura.valid && xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        pacote = leitura;
        xSemaphoreGive(dataMutex);
    }
}

void atualizaPagina(const DataPacket &snapshot, int pagina) {
    
    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(200)) != pdTRUE) {
        return;
    }

    lcd.clear();
    if (!snapshot.valid) {
        lcd.setCursor(0, 0);
        lcd.print("Aguardando dado");
        xSemaphoreGive(i2cMutex);
        return;
    }

    if (pagina == 0) {
        lcd.setCursor(0,0);
        lcd.print("Pressao Atm:");
        lcd.setCursor(0,1);
        lcd.print(snapshot.pressure_100);
    } else if (pagina == 1) {
        lcd.setCursor(0,0);
        lcd.print("Temperatura:");
        lcd.setCursor(0,1);
        lcd.print(snapshot.temperature);
    //} else if (pagina_atual == 2) {
        //lcd.setCursor(0,0);
        //lcd.print("Umidade:");
        //lcd.setCursor(0,1);
        //lcd.print(pacote.humidity);
    }

    xSemaphoreGive(i2cMutex);
}

/**
 * TAREFAS RTOS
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

void taskDisplay(void *pvParameters) {
    
    (void)pvParameters;


    int pagina_atual = 0;

    // número total de páginas para alternância circular com módulo (%)
    const int total_paginas = 2;

    // Captura o instante inicial em ticks para trocar de página em intervalo regular
    TickType_t xLastWakeTime = xTaskGetTickCount();

    // Converte o tempo de exibição de cada página (em ms) para ticks do FreeRTOS
    const TickType_t xFrequency = pdMS_TO_TICKS(INTERVALO_PAGINA);

    for (;;) {
        
        DataPacket copia;
        bool tem_copia = false;

        // Tenta obter dataMutex por até 100 ms para copiar os dados atuais com segurança
        if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            copia = pacote;
            tem_copia = true;

           
            xSemaphoreGive(dataMutex);
        }

        // Atualiza o LCD fora da seção crítica de dataMutex e avança para a próxima página
        if (tem_copia) {
            atualizaPagina(copia, pagina_atual);
            pagina_atual = (pagina_atual + 1) % total_paginas;
        }

        // Aguarda até o próximo instante programado para atualizar o display
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/**
 * SETUP E MAIN
 */

void setup() {
    Serial.begin(115200);
    delay(100);

    Serial.println("----#####----");
    Wire.begin(PIN_SDA,PIN_SCL);

    // --- Cria os primitivos do RTOS ---
    dataMutex = xSemaphoreCreateMutex();
    i2cMutex  = xSemaphoreCreateMutex();
    if (dataMutex == NULL || i2cMutex == NULL) {
        Serial.println("Erro ao criar mutex");
        while (1) { delay(1000); } // Trava a execução para indicar a falha
    }

    // Inicializacao do display LCD
    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        inicializarLCD();
        xSemaphoreGive(i2cMutex);
    }

    // Inicializacao do BME 280
    bool sensorOk = false;
    if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        sensorOk = bme.begin(ENDERECO_BME);
        xSemaphoreGive(i2cMutex);
    }

    if (!sensorOk) {
        Serial.println("Erro ao inicializar sensor. Verifique fiacao e endereco I2C.");
        while (1) { delay(1000); }
    }

    Serial.println("SETUP FINALIZADO...");
    Serial.println("INICIANDO COLETAS DO SENSOR...");

    xTaskCreatePinnedToCore(taskColetaDados, "Dados",   4096, NULL, 4, NULL, 1);
    xTaskCreatePinnedToCore(taskDisplay,     "Display", 4096, NULL, 2, NULL, 0);
}

void loop() {

    vTaskDelay(portMAX_DELAY);

}
