# Estrutura de slides: Estação Meteorológica com ESP32

Sistemas Embarcados, Projeto U3. Os slides seguem os três itens exigidos: contexto, arquitetura e estratégias. Há uma abertura e um fechamento. Sugestão de cerca de 12 a 15 slides.

## Abertura

**Slide 1: Capa**

- Estação Meteorológica com ESP32
- Sistemas Embarcados, Projeto U3
- Hugo Henrique de Vasconcelos Figueiredo, Normando de Almeida Rodrigues e Israel Soares de Castro Filho

## 1. Contextualização e motivação

**Slide 2: O problema**

- Medir temperatura e pressão de forma contínua é a base do monitoramento climático local.
- Um aparelho que só mostra o valor instantâneo perde a tendência. A pressão, por exemplo, só ganha sentido comparada às leituras anteriores.
- Um aparelho que só registra não serve a quem está diante dele.
- A solução é exibir os valores no LCD e gravar cada leitura em memória não volátil.

**Slide 3: Motivação e objetivo**

- **Custo e portabilidade:** ESP32, sensor I²C e flash SPI são baratos, e duas 18650 dispensam tomada.
- **Registro persistente:** a flash W25Qxx guarda as leituras sem depender de rede.
- **Valor didático:** o sistema coordena sensor, display e memória ao mesmo tempo, o que justifica o FreeRTOS e exercita I²C, SPI, serial e temporização.
- **Objetivo:** uma estação compacta, a bateria, que mede, exibe e salva temperatura e pressão.

**Slide 4: Funcionalidades**

- Medição no BMP280 a cada 2 s.
- LCD atualizado a cada 1 s (temperatura na linha 1, pressão na linha 2).
- Gravação na flash a cada 3 s, com verificação por releitura.
- Três tarefas FreeRTOS sincronizadas por mutexes.
- Visual sugerido: foto do LCD (Figura 4 do relatório) com 27,5 °C e 1010 hPa.

## 2. Arquitetura embarcada

**Slide 5: Visão geral do hardware**

- O ESP32 DevKit v1 é o nó central e o mestre dos dois barramentos.
- Componentes: sensor BMP280; LCD 16x2 com módulo PCF8574; flash W25Qxx; 2 baterias 18650 e conversor step-up de 5 V.
- Visual sugerido: diagrama de blocos (Figura 1) e foto do protótipo (Figura 2).

**Slide 6: Componentes e função de cada um**

- **ESP32:** dois núcleos, executa o firmware e fornece I²C, SPI e UART.
- **BMP280:** pressão e temperatura, I²C em `0x76`. A biblioteca Adafruit aplica a calibração.
- **LCD + PCF8574:** converte a interface paralela em dois fios, em `0x27`, e economiza pinos.
- **W25Qxx:** flash NOR serial. A gravação só muda bits de 1 para 0, então é preciso apagar o setor de 4096 bytes antes de regravar.
- **Alimentação:** 2×18650 em paralelo (3,7 V) e step-up para 5 V.

**Slide 7: Ligações (mapa de pinos)**

| Sinal | GPIO | Barramento | Dispositivos |
| --- | --- | --- | --- |
| SDA | 21 | I²C | BMP280 e LCD |
| SCL | 22 | I²C | BMP280 e LCD |
| MOSI | 23 | SPI | Flash |
| MISO | 19 | SPI | Flash |
| SCK | 18 | SPI | Flash |
| CS | 5 | SPI | Flash |

**Slide 8: Protocolos de comunicação**

- **I²C:** 2 fios, endereçamento de 7 bits, ESP32 como mestre. BMP280 (`0x76`) e LCD (`0x27`) compartilham o barramento, com acesso serializado por mutex.
- **SPI (VSPI):** 4 fios. A biblioteca SPIMemory envia os comandos de ID JEDEC, leitura, escrita e apagamento de setor.
- **UART:** 115200 baud, para depuração (inicialização, erros e endereço de cada pacote gravado).

**Slide 9: Arquitetura de software (FreeRTOS)**

- Três tarefas, cada uma em seu módulo.

| Tarefa | Prioridade | Núcleo | Período |
| --- | --- | --- | --- |
| Acquisition | 4 | 1 | 2 s |
| Storage | 2 | 0 | 3 s |
| Display | 2 | 0 | 1 s |

- Modelo produtor e consumidores. `Acquisition` produz; `Storage` e `Display` leem uma cópia de `globalData`.
- Mutexes: `dataMutex` protege os dados e `i2cMutex` protege o barramento.
- Visual sugerido: Figura 3 (tarefas e dados compartilhados).

## 3. Estratégias de desenvolvimento (assuntos da disciplina)

**Slide 10: Comunicação serial, I²C e SPI**

- **Serial:** canal de depuração a 115200 baud, igual ao `monitor_speed` do PlatformIO.
- **I²C:** scanner de endereços no firmware de testes. O `i2cMutex` evita sobreposição entre sensor e LCD. O display só reescreve a linha que mudou, sem `lcd.clear()`, para reduzir o tráfego.
- **SPI e flash:** log circular. O firmware verifica se o destino está apagado, apaga o setor se preciso, grava e confere por releitura com `memcmp`. Ao chegar ao fim, volta ao endereço 0.
- Um setor guarda 256 leituras (cerca de 12,8 min), e o apagamento só ocorre quando necessário, o que limita o desgaste.

**Slide 11: Temporização e sistema operacional de tempo real**

- Os períodos vêm do tick do FreeRTOS, com `pdMS_TO_TICKS`.
- `vTaskDelayUntil` (Acquisition e Display) mantém o período fixo, sem acumular atraso.
- `vTaskDelay` (Storage) dá período de 3 s mais o tempo de gravação.
- O instante de cada leitura vem de `millis()`.
- O projeto não usa timers de hardware nem software timers próprios.
- `xTaskCreatePinnedToCore` fixa a Acquisition no núcleo 1, com a maior prioridade, para que o LCD e a flash (núcleo 0) não atrasem a amostragem.
- Mutexes substituem variáveis globais livres e evitam condições de corrida.

**Slide 12: Metodologia de desenvolvimento e testes**

- O PlatformIO tem dois ambientes, `principal` e `testes`.
- O firmware de testes valida cada periférico isoladamente: scanner I²C, LCD, ID JEDEC e capacidade da flash, leitura do sensor a cada 5 s com gravação verificada.
- Proteções no firmware principal:
  - leituras NaN deixam `valid` falso;
  - a gravação é conferida por releitura;
  - falhas na inicialização interrompem o sistema com mensagem na serial;
  - timeouts nos mutexes evitam bloqueio permanente.
- O código é modular (`lib/acquisition`, `lib/storage`, `lib/display`).

## Fechamento

**Slide 13: Resultados e limitações**

- O protótipo funciona: o LCD exibe 27,5 °C e 1010 hPa e a flash registra os pacotes.
- Limitações:
  - `logAddress` volta a 0 após um reset;
  - coleta (2 s) e gravação (3 s) não são sincronizadas, então há pacotes repetidos;
  - pacotes inválidos também são gravados;
  - não há rotina para ler o log de volta;
  - `timestamp_ms` é relativo à partida.
- Ainda não foram medidos consumo, autonomia nem taxa de erro.

**Slide 14: Trabalhos futuros e conclusão**

- Próximos passos:
  1. Achar o primeiro endereço livre da flash na inicialização.
  2. Gravar só pacotes novos e válidos, sincronizando Storage e Acquisition.
  3. Criar uma rotina que leia o log e o envie pela serial.
  4. Medir consumo e autonomia.
- Conclusão: a estação é funcional e reúne I²C compartilhado, SPI, serial e temporização por ticks, organizados em tarefas FreeRTOS protegidas por mutex.
