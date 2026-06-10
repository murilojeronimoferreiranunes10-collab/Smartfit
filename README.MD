# SmartFit

Dispositivo IoT de monitoramento de saúde e atividade física baseado em **ESP32**, integrado a uma plataforma FIWARE via **MQTT**. Coleta batimentos cardíacos, saturação de oxigênio (SpO₂), temperatura corporal e contagem de passos, exibindo os dados em tempo real em um display OLED e publicando-os em um broker MQTT.

---

## Sumário

- [Visão Geral](#visão-geral)
- [Hardware Utilizado](#hardware-utilizado)
- [Pinagem](#pinagem)
- [Dependências de Software](#dependências-de-software)
- [Tópicos MQTT](#tópicos-mqtt)
- [Lógica de Sensores](#lógica-de-sensores)
- [Display OLED](#display-oled)
- [Alertas e Conquistas](#alertas-e-conquistas)
- [Fluxo de Reconexão](#fluxo-de-reconexão)
- [Como Compilar e Gravar](#como-compilar-e-gravar)
- [Estrutura do Projeto](#estrutura-do-projeto)

---

## Visão Geral

```
ESP32  →  MQTT Broker (FIWARE)  →  Dashboard / Backend
```

O firmware lê sensores a cada ciclo do `loop()`, publica métricas no broker MQTT a cada **5 segundos** e atualiza o display OLED. A reconexão Wi-Fi e MQTT é **não-bloqueante**: o dispositivo continua exibindo dados localmente mesmo sem conectividade.

---

## Hardware Utilizado

| Componente | Função |
|---|---|
| ESP32 | Microcontrolador principal |
| DHT22 | Temperatura ambiente/corporal |
| Potenciômetro (GPIO 34) | Simula o sensor MAX30102 (BPM + SpO₂) |
| MPU6050 (I²C) | Acelerômetro para contagem de passos |
| Display OLED SSD1306 128×64 (I²C) | Exibição local dos dados |

> **Nota de simulação:** Em ambiente Wokwi, o MAX30102 é substituído por um potenciômetro no GPIO 34. As zonas fisiológicas são mapeadas a partir do valor ADC (0–4095).

---

## Pinagem

| Sinal | GPIO |
|---|---|
| DHT22 – Data | 4 |
| Potenciômetro (MAX30102 sim.) | 34 (somente leitura) |
| I²C – SDA (MPU6050 + OLED) | 21 |
| I²C – SCL (MPU6050 + OLED) | 22 |

---

## Dependências de Software

Instale pelo **Arduino Library Manager** ou **PlatformIO**:

| Biblioteca | Versão recomendada |
|---|---|
| `WiFi` | built-in (ESP32 Arduino core) |
| `PubSubClient` | ≥ 2.8 |
| `DHT sensor library` (Adafruit) | ≥ 1.4 |
| `Adafruit MPU6050` | ≥ 2.2 |
| `Adafruit SSD1306` | ≥ 2.5 |
| `ArduinoJson` | ≥ 6.x |
| `Adafruit GFX Library` | ≥ 1.11 (dependência do SSD1306) |

---

## Tópicos MQTT

| Direção | Tópico | Conteúdo |
|---|---|---|
| Subscribe | `/TEF/lamp003/cmd` | Comandos: `lamp003@on\|` / `lamp003@off\|` |
| Publish | `/TEF/lamp003/attrs` | JSON com todas as métricas |
| Publish | `/TEF/lamp003/attrs/bpm` | Frequência cardíaca (int) |
| Publish | `/TEF/lamp003/attrs/spo2` | Saturação O₂ (float, 1 casa) |
| Publish | `/TEF/lamp003/attrs/sensor` | Temperatura (float, 1 casa) |
| Publish | `/TEF/lamp003/attrs/alert` | `high_bpm` ou `low_spo2` |
| Publish | `/TEF/lamp003/attrs/achievement` | `step_goal` (≥ 5.000 passos) |

### Payload JSON (attrs)

```json
{
  "device": "lamp003",
  "ts": 123456,
  "bpm": 72,
  "spo2": 98.2,
  "steps": 1340,
  "temp": 36.5
}
```

---

## Lógica de Sensores

### DHT22 – Temperatura
Leitura direta via `dht.readTemperature()`. Valores `NaN` são descartados e o último valor válido é mantido.

### Potenciômetro → BPM + SpO₂ (simulação MAX30102)

O ADC 12-bit (0–4095) é dividido em quatro zonas:

| Faixa ADC | Estado | BPM | SpO₂ |
|---|---|---|---|
| < 50 | Sem dedo | 0 | 0% |
| 50 – 799 | Repouso | 50–65 | 95–96% |
| 800 – 2.799 | Normal | 65–100 | 96–99% |
| 2.800 – 4.095 | Esforço | 100–180 | 92–96% |

Ruído fisiológico é adicionado via `random()` para simular variabilidade real.

### MPU6050 – Contagem de Passos
A cada leitura, calcula a magnitude do vetor de aceleração. Se a variação em relação à leitura anterior for maior que **2,5 m/s²**, incrementa `stepCount`. Threshold ajustável conforme sensibilidade desejada.

---

## Display OLED

Layout da tela 128×64 px:

```
lamp003                OK
FC:  72 bpm
SpO2: 98.2%
Passos: 1340
Temp: 36.5 C
```

O status de rede é exibido no canto superior direito: `OK`, `NoMQTT` ou `NoWiFi`.

---

## Alertas e Conquistas

| Condição | Tópico | Payload |
|---|---|---|
| BPM > 100 | `.../alert` | `high_bpm` |
| SpO₂ > 0 e < 94% | `.../alert` | `low_spo2` |
| Passos ≥ 5.000 | `.../achievement` | `step_goal` |

---

## Fluxo de Reconexão

```
loop()
 ├─ Wi-Fi desconectado?
 │   ├─ Intervalo ≥ 10s → tenta reconectar
 │   └─ Atualiza display e retorna
 ├─ MQTT desconectado?
 │   ├─ Intervalo ≥ 5s → tenta conectar + subscribe
 │   └─ Atualiza display e retorna
 └─ Tudo OK → lê sensores → publica a cada 5s → atualiza display
```

---

## Como Compilar e Gravar

### Arduino IDE

1. Instale o **ESP32 board package** via Boards Manager (URL: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`).
2. Instale todas as bibliotecas listadas em [Dependências](#dependências-de-software).
3. Selecione a placa: `ESP32 Dev Module`.
4. Ajuste `SSID`, `PASSWORD` e `BROKER_MQTT` no topo do arquivo.
5. Compile e grave.

### PlatformIO

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    knolleary/PubSubClient
    adafruit/DHT sensor library
    adafruit/Adafruit MPU6050
    adafruit/Adafruit SSD1306
    adafruit/Adafruit GFX Library
    bblanchon/ArduinoJson
```

### Simulação (Wokwi)

Importe o arquivo `.ino` no [Wokwi](https://wokwi.com) com os seguintes componentes: ESP32, DHT22, potenciômetro no GPIO 34, MPU6050 e SSD1306 nos GPIOs 21/22.

---

## Estrutura do Projeto

```
carefit-lamp003/
├── carefit_lamp003.ino   # Firmware principal
└── README.md             # Este arquivo
```

---

## Configurações Rápidas

| Parâmetro | Constante | Padrão |
|---|---|---|
| Intervalo de publicação | `PUBLISH_INTERVAL` | 5.000 ms |
| Retry MQTT | `MQTT_RETRY_INTERVAL` | 5.000 ms |
| Retry Wi-Fi | `WIFI_RETRY_INTERVAL` | 10.000 ms |
| Threshold de passo | `2.5` (m/s²) | hardcoded em `countSteps()` |
| Meta de passos | `5000` | hardcoded em `publishMetrics()` |

---

## Integrantes

Murilo Jeronimo Ferreira Nunes RM 560641
Vinicius Kozonoe Guaglini RM  567264 
Bruno Santos Castilho RM 5667994 
