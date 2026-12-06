# Estação Meteorológica com ESP32

Estação meteorológica compacta, alimentada por duas baterias 18650, que mede **temperatura** e **pressão atmosférica**, mostra os valores em um display LCD 16x2 e **grava cada leitura em uma memória flash W25Qxx** para análise posterior.

O firmware roda sobre **FreeRTOS** e é dividido em três tarefas: `Acquisition` (leitura do sensor), `Storage` (registro na flash) e `Display` (atualização do LCD).

Projeto U3 da disciplina de **Sistemas Embarcados**.

**Autores:** 
- Hugo Henrique de Vasconcelos Figueiredo
- Normando de Almeida Rodrigues
- Israel Soares de Castro Filho.

![Protótipo montado em protoboard](docs/projeto_funcional.jpg)

## Funcionalidades

| Funcionalidade | Descrição |
|---|---|
| Medição | Temperatura e pressão lidas no sensor BMP280 (I²C) a cada 2 s |
| Exibição | Temperatura na linha 1 e pressão (hPa) na linha 2 do LCD 16x2 (I²C), atualizadas a cada 1 s |
| Registro | Pacote com instante, pressão, temperatura e indicador de validade gravado a cada 3 s na flash W25Qxx (SPI), com verificação por releitura |
| Execução concorrente | Três tarefas FreeRTOS sincronizadas por mutexes |
| Alimentação | Duas baterias 18650 em paralelo e conversor step-up para 5 V |

Exemplo do que o LCD mostra:

```
Temp: 27.5°C
Pres: 1010 hPa
```

Enquanto não há leitura válida, o display exibe "Aguardando dado dos sensores...".

## Componentes

- ESP32 DevKit v1
- Sensor BMP280 (I²C, endereço `0x76`)
- Display LCD 16x2 com módulo I²C PCF8574 (endereço `0x27`)
- Memória flash serial W25Qxx (SPI)
- 2 baterias 18650 em paralelo (3,7 V)
- Conversor step-up para 5 V
- Protoboard, jumpers e suporte para as baterias

## Ligações

| Sinal | GPIO do ESP32 | Barramento | Dispositivos |
|---|---|---|---|
| SDA | 21 | I²C | BMP280 e LCD |
| SCL | 22 | I²C | BMP280 e LCD |
| MOSI | 23 | SPI (VSPI) | Flash W25Qxx |
| MISO | 19 | SPI (VSPI) | Flash W25Qxx |
| SCK | 18 | SPI (VSPI) | Flash W25Qxx |
| CS | 5 | SPI (VSPI) | Flash W25Qxx |

- **Serial (UART):** 115200 baud, usada para depuração (inicialização, erros e confirmação de cada pacote gravado).
- **Alimentação:** as duas 18650 alimentam o conversor step-up, que entrega 5 V ao ESP32 e ao LCD.

## Arquitetura de software

O projeto usa o framework Arduino sobre o ESP32 (cujo núcleo executa FreeRTOS). Cada tarefa vive em um módulo próprio (`lib/acquisition`, `lib/storage` e `lib/display`). O `main.cpp` apenas inicializa os periféricos e cria as tarefas; o `loop()` fica vazio.

| Tarefa | Função | Prioridade | Núcleo | Período |
|---|---|---|---|---|
| Acquisition | Lê pressão e temperatura no BMP280 e publica em `globalData` | 4 | 1 | 2 s (`vTaskDelayUntil`) |
| Storage | Copia `globalData` e grava o pacote na flash | 2 | 0 | 3 s (`vTaskDelay`) |
| Display | Copia `globalData` e atualiza o LCD | 2 | 0 | 1 s (`vTaskDelayUntil`) |

Cada tarefa tem pilha de 4096 bytes.

### Dados compartilhados e sincronização

Modelo produtor/consumidores: a `Acquisition` produz; `Storage` e `Display` consomem.

- **`globalData`:** estrutura `DataPacket` com `timestamp_ms`, pressão (hPa), temperatura (°C) e o indicador `valid` (falso se o sensor devolver NaN). Ocupa tipicamente 16 bytes.
- **`dataMutex`:** protege `globalData`.
- **`i2cMutex`:** serializa o uso do barramento I²C entre o BMP280 e o LCD.
- **Tempos limite:** `Acquisition` e `Display` esperam até 200 ms pelo I²C e 100 ms pelos dados; se não conseguem, pulam o ciclo. A `Storage` espera sem limite (`portMAX_DELAY`) pelo `dataMutex`.

### Inicialização

1. Abre a serial a 115200 baud e inicia o I²C nos GPIO 21 e 22.
2. Cria os dois mutexes (se falhar, trava com mensagem na serial).
3. `Display::setup()` inicializa o LCD, mostra a tela de abertura por 1,5 s e cadastra o caractere de grau.
4. `Acquisition::setup()` inicia o BMP280 em `0x76`.
5. `Storage::setup()` inicia o SPI, detecta a flash e lê o identificador JEDEC e a capacidade.
6. Cria as três tarefas. Qualquer falha nas etapas 3 a 5 interrompe a inicialização com mensagem de erro.

## Registro na flash

O registro é um **log circular** de pacotes consecutivos de 16 bytes:

1. Antes de gravar, lê o destino em blocos de 32 bytes e verifica se está apagado (`0xFF`).
2. Se estiver ocupado, apaga o setor de 4096 bytes correspondente.
3. Grava o pacote e o lê de volta, comparando com `memcmp`; divergências são registradas como erro.
4. Ao chegar ao fim da memória, volta ao endereço 0.

Um setor guarda 256 leituras (cerca de 12,8 minutos no período de 3 s). O apagamento só ocorre quando necessário, o que limita o desgaste da flash.

## Compilação e testes

O projeto usa [PlatformIO](https://docs.platformio.org/en/stable/platforms/espressif32.html) com dois ambientes:

- **principal:** compila o `main.cpp` (firmware completo);
- **testes:** compila o `testes.cpp`, que valida o hardware isoladamente: scanner I²C (confirma `0x27` e `0x76`), LCD, identificação da flash (JEDEC e capacidade) e leitura do sensor a cada 5 s com gravação verificada.

Bibliotecas utilizadas:

- `Adafruit BMP280` e `Adafruit Unified Sensor`
- `LiquidCrystal_I2C`
- `SPIMemory`

O `monitor_speed` no `platformio.ini` é 115200, igual à serial do firmware.

## Limitações conhecidas

- **Endereço do log:** `logAddress` começa em 0 a cada reinício, então após um reset o registro volta ao início e apaga setores já ocupados, perdendo o histórico.
- **Períodos independentes:** coleta (2 s) e gravação (3 s) não são sincronizadas; alguns pacotes se repetem e outras leituras não chegam à flash. O `timestamp_ms` permite identificar repetições.
- **Leitura inválida:** a `Storage` grava o pacote mesmo com `valid` falso (por exemplo, antes da primeira leitura).
- **Recuperação dos dados:** não há rotina para ler o log de volta; a análise exige leitura direta da flash.
- **Instante relativo:** `timestamp_ms` vem de `millis()`, ou seja, é o tempo desde a inicialização, e não data e hora.

## Referências

- [FreeRTOS: `vTaskDelayUntil()`](https://freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/02-vTaskDelayUntil) e [`vTaskDelay()`](https://freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/01-vTaskDelay)
- [FreeRTOS: mutexes](https://www.freertos.org/Documentation/02-Kernel/04-API-references/10-Semaphore-and-Mutexes/06-xSemaphoreCreateMutex)
- [Espressif: ESP-IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/v5.2.3/esp32/api-reference/system/freertos_idf.html)
- [Adafruit BMP280 Library](https://github.com/adafruit/Adafruit_BMP280_Library) e [Bosch BMP280](https://bosch-sensortec.com/products/environmental-sensors/pressure-sensors/bmp280)
- [SPIMemory](https://github.com/Marzogh/SPIMemory)
- [LiquidCrystal I2C](https://reference.arduino.cc/reference/en/libraries/liquidcrystal-i2c)