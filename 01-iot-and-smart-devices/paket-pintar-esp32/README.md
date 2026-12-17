<div align="center">

# 🎁 Paket Pintar ESP32

**Smart Voice-Activated IoT Package System**

[![Last Commit](https://img.shields.io/badge/last_update-10_Jan_2026-brightgreen?style=for-the-badge)](https://github.com/ficrammanifur/paket-pintar-esp32)
[![Language](https://img.shields.io/badge/language-Python_|_C++-00599C?style=for-the-badge&logo=python&logoColor=white)](https://www.python.org/)
[![Platform](https://img.shields.io/badge/platform-ESP32--C3_OLED-00ADD8?style=for-the-badge&logo=espressif&logoColor=white)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/framework-Arduino_|_Flask-000000?style=for-the-badge&logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![AI](https://img.shields.io/badge/AI-Google_Gemini-4285F4?style=for-the-badge&logo=google&logoColor=white)](https://ai.google.dev/)
[![MQTT](https://img.shields.io/badge/MQTT-Mosquitto-3C5280?style=for-the-badge&logo=mqtt&logoColor=white)](https://mosquitto.org/)
[![License](https://img.shields.io/badge/license-MIT-green?style=for-the-badge)](LICENSE)

*Advanced IoT system combining voice interaction, AI intelligence, and edge computing*

**📍 Tangerang, Indonesia** | **🗓️ Updated January 10, 2026**

</div>

---

## 📑 Daftar Isi (Table of Contents)

- [✨ Features](#-features)
- [🧩 Komponen Utama](#-komponen-utama)
- [🏗️ Arsitektur Sistem](#-arsitektur-sistem)
- [🔄 Alur Kerja Sistem](#-alur-kerja-sistem)
- [📁 Struktur Project](#-struktur-project)
- [🚀 Quick Start](#-quick-start)
- [📚 Dokumentasi Lengkap](#-dokumentasi-lengkap)
- [🔌 API Endpoints](#-api-endpoints)
- [⚙️ Konfigurasi](#️-konfigurasi)
- [🔧 Troubleshooting](#-troubleshooting)

---

## ✨ Features

- **🎤 Voice Interaction** - Natural speech-to-text (STT) dan text-to-speech (TTS)
- **🤖 AI Assistant** - Powered by Google Gemini API dengan intelligent responses
- **🔊 Text-to-Speech** - Automatic voice output dengan Google TTS (gTTS)
- **📡 Real-time Audio Streaming** - PCM audio transmission to ESP32 via TCP/I2S
- **🌐 MQTT Integration** - Real-time status monitoring dengan Mosquitto broker
- **⏰ Wake Word Detection** - Responds to "Halo Paket", "Hai Paket", dll
- **❤️ Health Monitoring** - Real-time health checks dan comprehensive logging
- **🧠 Auto Model Selection** - Automatically selects available Gemini models
- **🔐 Secure Communication** - Encrypted MQTT dengan optional authentication

---

## 🧩 Komponen Utama

| Component | Teknologi | Status |
|-----------|-----------|--------|
| **ESP32 Hardware** | ESP32-C3, OLED, INMP441, MAX98357A, Servo | ✅ Aktif |
| **Backend Server** | Flask + Python 3.9+ | ✅ Aktif |
| **AI Engine** | Google Gemini API | ✅ Aktif |
| **MQTT Broker** | Mosquitto (Docker) | ✅ Aktif |
| **Frontend** | HTML5, JavaScript, CSS3 | ✅ Aktif |

---

## 🏗️ Arsitektur Sistem

### Diagram Blok Sistem

```mermaid
graph TB
    subgraph Hardware["🔧 Hardware Layer"]
        ESP32["ESP32-C3<br/>Microcontroller"]
        MIC["INMP441<br/>I2S Microphone"]
        SPEAKER["MAX98357A<br/>I2S Amplifier"]
        OLED["SSD1306<br/>OLED Display"]
        SERVO["SG90<br/>Servo Motor"]
    end
    
    subgraph Network["🌐 Network Layer"]
        TCP["TCP/IP<br/>Audio Stream"]
        MQTT["MQTT<br/>Message Broker"]
    end
    
    subgraph Server["🖥️ Server Layer"]
        FLASK["Flask Backend<br/>app.py + main.py"]
        GEMINI["Gemini AI<br/>google-generativeai"]
        TTS["gTTS<br/>Text-to-Speech"]
        STT["Speech Recognition<br/>STT Module"]
    end
    
    ESP32 -->|I2S Audio| MIC
    ESP32 -->|I2S Audio| SPEAKER
    ESP32 -->|I2C| OLED
    ESP32 -->|PWM| SERVO
    ESP32 -->|TCP| TCP
    ESP32 -->|MQTT| MQTT
    FLASK -->|STT/TTS| STT
    FLASK -->|STT/TTS| TTS
    FLASK -->|Query| GEMINI
    FLASK -->|Listen| MQTT
    TCP -->|PCM Audio| SPEAKER
```

### Diagram Alur Data

```mermaid
sequenceDiagram
    participant ESP32
    participant Server as Flask Server
    participant Gemini as Gemini API
    participant MQTT as MQTT Broker
    
    ESP32->>Server: 1. Send audio (TCP)
    Server->>Server: 2. Convert to text (STT)
    Server->>Gemini: 3. Ask AI (query)
    Gemini->>Server: 4. Get response
    Server->>Server: 5. Convert to speech (TTS)
    Server->>ESP32: 6. Send audio (TCP)
    ESP32->>ESP32: 7. Play audio (Speaker)
    Server->>MQTT: 8. Publish status
    MQTT->>ESP32: 9. Broadcast message
```

### Flowchart Sistem

```mermaid
flowchart TD
    START([Boot ESP32]) --> INIT["Initialize Hardware<br/>- I2S (Mic + Speaker)<br/>- I2C (OLED)<br/>- PWM (Servo)"]
    INIT --> CONNECT["Connect to WiFi<br/>& MQTT Broker"]
    CONNECT --> DISPLAY["Display Status<br/>on OLED"]
    DISPLAY --> LISTEN["Listen for Audio<br/>Input from Mic"]
    LISTEN --> SEND["Send Audio Stream<br/>to Server TCP"]
    SEND --> WAIT["Wait for Response"]
    WAIT --> RECV["Receive Audio<br/>from Server"]
    RECV --> PLAY["Play Audio<br/>on Speaker"]
    PLAY --> MQTT_LISTEN["Listen MQTT<br/>Messages"]
    MQTT_LISTEN --> CHECK{Wake Word<br/>Detected?}
    CHECK -->|Yes| LISTEN
    CHECK -->|No| LISTEN
```

---

## 🔄 Alur Kerja Sistem

### 1. Inisialisasi Sistem

```
[ESP32 Boot]
    ↓
[Load WiFi Config]
    ↓
[Connect to WiFi]
    ↓
[Initialize I2S (Mic & Speaker)]
    ↓
[Initialize I2C (OLED)]
    ↓
[Connect to MQTT Broker]
    ↓
[Display "Ready" on OLED]
    ↓
[Start Main Loop]
```

### 2. Pembacaan Data (Main Loop)

```
[Listening for Audio]
    ↓
[User speaks / Wake word detected]
    ↓
[Capture Audio via I2S Mic]
    ↓
[Buffer Audio to TCP Connection]
    ↓
[Send to Server via TCP]
    ↓
[Wait for Server Response]
    ↓
[Receive Response Audio]
    ↓
[Play Audio via I2S Speaker]
    ↓
[Update Status on OLED]
    ↓
[Loop Back to Listening]
```

---

## 📁 Struktur Project

```
paket-pintar-esp32/
├── esp32/                           # 🔧 ESP32 Arduino Firmware
│   ├── sketch.ino                   # Main sketch untuk ESP32-C3
│   ├── wiring.md                    # 📋 Panduan wiring & pinout
│   └── test/                        # Test sketches
│       ├── test_mic_basic.ino
│       ├── test_speaker_basic.ino
│       ├── test_i2c_oled.ino
│       ├── test_mqtt_connect.ino
│       ├── test_tcp_audio.ino
│       └── test_servo_control.ino
│
├── mqtt_broker/                     # 🌐 MQTT Configuration
│   ├── docker-compose.yml           # Docker Compose untuk Mosquitto
│   └── mosquitto.conf               # Konfigurasi Mosquitto
│
├── server/                          # 🖥️ Flask Backend + Gemini AI
│   ├── gemini/                      # Modul Google Gemini AI
│   │   ├── cek_api.py               # Check Gemini API key validity
│   │   ├── cek_model.py             # List available Gemini models
│   │   ├── test_gemini.py           # Test Gemini integration
│   │   └── .env                     # Environment variables (API key)
│   │
│   ├── static/
│   │   └── audio/                   # Temporary TTS audio files
│   │
│   ├── app.py                       # Flask app + API endpoints
│   ├── main.py                      # Entry point server
│   ├── record_and_send.py           # Test: record mic → send to ESP32
│   ├── send_audio.py                # Helper: send PCM to ESP32 TCP
│   ├── requirements.txt             # Python dependencies
│   └── .env                         # Server environment variables
│
└── web/                             # 💻 Frontend Web UI
    ├── index.html                   # Main web interface
    ├── main.js                      # JavaScript logic
    └── style.css                    # Styling
```

---

## 🚀 Quick Start

### Hardware Setup
See [esp32/wiring.md](esp32/wiring.md) untuk panduan wiring lengkap dengan diagram pinout.

### Server Setup
```bash
# 1. Navigate to server directory
cd server

# 2. Install dependencies
pip install -r requirements.txt

# 3. Configure .env
cat > .env << EOF
GOOGLE_API_KEY=your_gemini_api_key_here
MQTT_BROKER=localhost
MQTT_PORT=1883
SERVER_PORT=5000
EOF

# 4. Start Flask server
python main.py
```

### MQTT Broker Setup
```bash
cd mqtt_broker
docker-compose up -d
```

### Flash ESP32
```bash
# 1. Open Arduino IDE
# 2. Load esp32/sketch.ino
# 3. Configure board: ESP32-C3
# 4. Select correct COM port
# 5. Upload sketch
```

---

## 📚 Dokumentasi Lengkap

| Dokumentasi | Deskripsi | Link |
|-------------|-----------|------|
| **Hardware Guide** | Pinout, wiring, komponen | [esp32/wiring.md](esp32/wiring.md) |
| **Software Setup** | Installation & configuration | [server/README.md](../server/README.md) |
| **API Reference** | Endpoint documentation | [server/API_DOCUMENTATION.md](../server/API_DOCUMENTATION.md) |
| **MQTT Guide** | Topic, payload, integration | [server/MQTT_GUIDE.md](../server/MQTT_GUIDE.md) |

---

## 🔌 API Endpoints

### Text-to-Speech
```http
POST /api/tts
Content-Type: application/json

{
  "text": "Halo, selamat datang di Paket Pintar"
}
```

### Speech-to-Text
```http
POST /api/stt
Content-Type: application/octet-stream

[binary PCM audio data]
```

### Gemini Chat
```http
POST /api/chat
Content-Type: application/json

{
  "message": "Apa cuaca hari ini?"
}
```

For complete API documentation, see [server/API_DOCUMENTATION.md](../server/API_DOCUMENTATION.md)

---

## ⚙️ Konfigurasi

### Environment Variables (server/.env)
```env
# Google Gemini API
GOOGLE_API_KEY=sk-xxx...

# MQTT Configuration
MQTT_BROKER=localhost
MQTT_PORT=1883
MQTT_USERNAME=optional
MQTT_PASSWORD=optional

# Server Configuration
SERVER_PORT=5000
FLASK_ENV=development
LOG_LEVEL=INFO

# Audio Configuration
SAMPLE_RATE=16000
CHANNELS=1
CHUNK_SIZE=4096
```

### ESP32 Configuration (sketch.ino)
```cpp
// WiFi Configuration
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// Server Configuration
const char* serverIP = "192.168.1.100";
const int serverPort = 5000;

// MQTT Configuration
const char* mqttBroker = "192.168.1.100";
const int mqttPort = 1883;
```

---

## 🔧 Troubleshooting

### ESP32 Not Connecting to WiFi
- Check SSID dan password di sketch.ino
- Verify WiFi signal strength
- Check serial monitor untuk error messages

### No Audio Output
- Verify wiring untuk MAX98357A speaker
- Check volume setting di code
- Test dengan simple tone generation

### MQTT Connection Failed
- Verify mosquitto container is running: `docker ps`
- Check MQTT broker address dan port
- Check firewall settings

### Gemini API Error
- Verify GOOGLE_API_KEY di .env file
- Check API key validity: `python gemini/cek_api.py`
- Check internet connection

For more detailed troubleshooting, see [server/README.md](../server/README.md#troubleshooting)

---

## 📊 Performance & Optimization

### Memory Usage
- ESP32 SRAM: ~300KB available (audio buffer takes ~50KB)
- Flask server: ~150MB (with all dependencies)

### Audio Quality
- Sample Rate: 16kHz (optimal untuk STT)
- Bit Depth: 16-bit PCM
- Channels: Mono (1 channel)

### Network
- TCP Connection: ~100ms latency untuk audio stream
- MQTT: QoS 1 untuk reliable message delivery

---

## 🎯 Roadmap

- [ ] Multi-language support (Bahasa Indonesia, English, Sundanese)
- [ ] Advanced NLU dengan entity extraction
- [ ] Cloud backup untuk voice logs
- [ ] Mobile app untuk monitoring
- [ ] Integration dengan home automation (IFTTT, Home Assistant)
- [ ] Machine learning untuk personalization

---

## 📄 License

This project is licensed under the MIT License - see LICENSE file for details.

---

## 👨‍💻 Author

**Paket Pintar Development Team**
- 📍 Tangerang, Indonesia
- 🗓️ January 2026

---

<div align="center">

**⭐ Jika project ini berguna, please give a star!**

</div>
