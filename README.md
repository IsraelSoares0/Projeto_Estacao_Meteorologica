# Estação Meteorológica com ESP32

> **ATENCAO: ESSE READ ME É TEMPORÁRIO**

Estação meteorológica compacta, alimentada por baterias 18650, que mede temperatura, umidade e pressão atmosférica e mostra os dados em um display LCD 16x2, alternando entre páginas automaticamente. Opcionalmente, envia as leituras via MQTT.

## Componentes

**Essenciais**

- ESP32 DevKit v1;
- Sensor GY-BME280 (I²C);
- Display LCD 16x2 com módulo I²C (PCF8574);
- 2 baterias 18650;
- Regulador/conversor para 5 V;
- Protoboard ou placa perfurada, jumpers e caixa;

**Opcionais**

- **MQTT:** envio dos dados via Wi-Fi para um broker;
- **Sensor de luminosidade:** BH1750 (I²C) ou LDR com resistor de 10 kΩ;
- **Módulo de horário:** RTC DS3231;

## Páginas do display

| Página | Conteúdo |
|---|---|
| 1 | Temperatura e umidade |
| 2 | Pressão atmosférica |
| 3 (opcional) | Luminosidade (lux) |
| 4 (opcional) | Data e hora |

A troca de página ocorre a cada 4 a 5 segundos.

## MQTT (opcional)

Tópicos sugeridos, publicados a cada 1 a 5 minutos:

```
estacao/temperatura
estacao/umidade
estacao/pressao
estacao/luminosidade
```

## Bibliotecas

- `Adafruit BME280` e `Adafruit Unified Sensor`
- `LiquidCrystal_I2C`
- `PubSubClient` (MQTT)
- `BH1750` (sensor de luz)
- `Rtc by Makuna` (DS1302)

## Alimentação

Duas 18650 em paralelo (3,7 V) com módulo de proteção, alimentando o ESP32 e o LCD por meio de um regulador. Com display e Wi-Fi sempre ativos, a autonomia é de horas a poucos dias. Para estender, desligue a luz de fundo do LCD ou use *deep sleep* entre as leituras.

## Licença

A definir