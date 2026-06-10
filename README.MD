# 🩺 SmartFit

<div align="center">

![ESP32](https://img.shields.io/badge/ESP32-IoT-blue)
![MQTT](https://img.shields.io/badge/MQTT-FIWARE-green)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-orange)
![Status](https://img.shields.io/badge/Status-Functional-success)

### Monitoramento Inteligente de Saúde e Atividade Física

Sistema IoT baseado em ESP32 para monitoramento em tempo real de sinais vitais e atividade física, integrado à plataforma FIWARE através do protocolo MQTT.

</div>

---

## 📖 Sobre o Projeto

O **SmartFit** é uma solução IoT desenvolvida para monitorar indicadores de saúde e atividade física em tempo real.

O dispositivo coleta informações dos sensores conectados ao ESP32, processa os dados localmente e os envia para uma plataforma FIWARE via MQTT, permitindo acompanhamento remoto através de dashboards e aplicações web.

### Dados Monitorados

* ❤️ Frequência Cardíaca (BPM)
* 🫁 Saturação de Oxigênio (SpO₂)
* 🌡️ Temperatura Corporal
* 👣 Contagem de Passos
* 📶 Status de Conectividade

---

# 🏗️ Arquitetura do Sistema

<div align="center">

![Arquitetura SmartFit](Drawio.png)

</div>

### Fluxo de Funcionamento

```text
Sensores
   ↓
ESP32
   ↓
Broker MQTT
   ↓
FIWARE
   ↓
Dashboard / Backend
```

---

# ⚙️ Hardware Utilizado

| Componente    | Função                         |
| ------------- | ------------------------------ |
| ESP32         | Microcontrolador principal     |
| DHT22         | Leitura de temperatura         |
| Potenciômetro | Simulação do MAX30102          |
| MPU6050       | Detecção de movimento e passos |
| OLED SSD1306  | Exibição local dos dados       |

---

# 🔌 Pinagem

| Dispositivo   | GPIO    |
| ------------- | ------- |
| DHT22 Data    | GPIO 4  |
| Potenciômetro | GPIO 34 |
| OLED SDA      | GPIO 21 |
| OLED SCL      | GPIO 22 |
| MPU6050 SDA   | GPIO 21 |
| MPU6050 SCL   | GPIO 22 |

---

# 📡 Comunicação MQTT

## Tópicos Publicados

| Tópico                           | Descrição             |
| -------------------------------- | --------------------- |
| `/TEF/lamp003/attrs`             | Dados completos       |
| `/TEF/lamp003/attrs/bpm`         | Frequência cardíaca   |
| `/TEF/lamp003/attrs/spo2`        | Saturação de oxigênio |
| `/TEF/lamp003/attrs/sensor`      | Temperatura           |
| `/TEF/lamp003/attrs/alert`       | Alertas médicos       |
| `/TEF/lamp003/attrs/achievement` | Conquistas            |

## Tópico Assinado

| Tópico             |
| ------------------ |
| `/TEF/lamp003/cmd` |

---

# 📄 Exemplo de Payload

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

# 🧠 Lógica dos Sensores

## ❤️ BPM e Saturação (MAX30102 Simulado)

O potenciômetro substitui o sensor MAX30102 durante a simulação no Wokwi.

| ADC         | Estado         |
| ----------- | -------------- |
| 0 - 49      | Sem dedo       |
| 50 - 799    | Repouso        |
| 800 - 2799  | Normal         |
| 2800 - 4095 | Esforço físico |

---

## 👣 Contagem de Passos

O MPU6050 calcula a magnitude da aceleração.

Quando:

```text
ΔAceleração > 2.5 m/s²
```

um novo passo é registrado.

---

## 🌡️ Temperatura

Obtida através do sensor DHT22.

Valores inválidos (NaN) são descartados automaticamente.

---

# 🖥️ Interface OLED

```text
lamp003                OK

FC:      72 bpm
SpO2:    98.2%
Passos:  1340
Temp:    36.5 C
```

### Status de Rede

| Status | Significado        |
| ------ | ------------------ |
| OK     | Tudo conectado     |
| NoMQTT | MQTT desconectado  |
| NoWiFi | Wi-Fi desconectado |

---

# 🚨 Alertas Inteligentes

| Evento          | Condição      |
| --------------- | ------------- |
| Taquicardia     | BPM > 100     |
| Baixa Saturação | SpO₂ < 94%    |
| Meta de Passos  | ≥ 5000 passos |

---

# 🔄 Fluxo de Reconexão

```text
loop()

├── WiFi conectado?
│
├── MQTT conectado?
│
├── Ler Sensores
│
├── Atualizar OLED
│
└── Publicar Dados
```

Reconexões são realizadas automaticamente sem interromper a execução local.

---

# 🚀 Executando o Projeto

## Arduino IDE

### 1. Instale o suporte ESP32

```text
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

### 2. Instale as bibliotecas

```text
PubSubClient
DHT Sensor Library
Adafruit MPU6050
Adafruit SSD1306
Adafruit GFX
ArduinoJson
```

### 3. Selecione a placa

```text
ESP32 Dev Module
```

### 4. Configure

```cpp
SSID
PASSWORD
BROKER_MQTT
```

### 5. Compile e Grave

---

# 💻 PlatformIO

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

---

# 🌐 Simulação no Wokwi

Componentes utilizados:

* ESP32
* DHT22
* Potenciômetro
* MPU6050
* OLED SSD1306

Todos conectados conforme a pinagem descrita anteriormente.

---

# 📂 Estrutura do Projeto

```text
SmartFit/
│
├── carefit_lamp003.ino
├── Drawio.png
└── README.md
```

---

# 👨‍💻 Integrantes

| Nome                           | RM     |
| ------------------------------ | ------ |
| Murilo Jeronimo Ferreira Nunes | 560641 |
| Vinicius Kozonoe Guaglini      | 567264 |
| Bruno Santos Castilho          | 566794 |

---

<div align="center">

### FIAP - Global Solution 2026

SmartFit • IoT • Saúde Digital • ESP32 • MQTT • FIWARE

</div>
