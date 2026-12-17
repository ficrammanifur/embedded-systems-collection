# 📡 MQTT Integration Guide

**Real-time Communication with ESP32 & Server**

## Overview

MQTT (Message Queuing Telemetry Transport) provides lightweight, publish-subscribe messaging for real-time ESP32 ↔ Server communication, status monitoring, and remote commands.

**Broker Used:** Mosquitto (open-source, lightweight)

---

## 📑 Table of Contents

- [MQTT Overview](#mqtt-overview)
- [Topic Hierarchy](#topic-hierarchy)
- [Publish/Subscribe Topics](#publishsubscribe-topics)
- [Message Payloads](#message-payloads)
- [Setup & Connection](#setup--connection)
- [Testing](#testing)
- [Troubleshooting](#troubleshooting)

---

## MQTT Overview

### What is MQTT?

MQTT is a lightweight publish-subscribe protocol designed for IoT:

- **Lightweight:** Minimal bandwidth & processing
- **Publish-Subscribe:** Decoupled communication
- **QoS Levels:** Reliable message delivery
- **Real-time:** Low latency messaging

### Architecture

```mermaid
graph LR
    ESP32["📱 ESP32<br/>MQTT Client"]
    BROKER["🌐 MQTT Broker<br/>(Mosquitto)"]
    SERVER["🖥️ Flask Server<br/>MQTT Client"]
    WEB["💻 Web UI<br/>MQTT Client"]
    
    ESP32 -->|Publish| BROKER
    SERVER -->|Publish| BROKER
    WEB -->|Subscribe| BROKER
    BROKER -->|Message| ESP32
    BROKER -->|Message| SERVER
    BROKER -->|Message| WEB
```

---

## Topic Hierarchy

```
paket-pintar/
├── device/
│   ├── esp32/
│   │   ├── status/              # Device status
│   │   ├── command/             # Control commands
│   │   ├── audio/               # Audio stream info
│   │   └── telemetry/           # Sensor data
│   └── server/
│       ├── status/              # Server health
│       ├── response/            # AI responses
│       └── error/               # Error logs
├── system/
│   ├── health/                  # System health
│   └── config/                  # Configuration updates
└── debug/                        # Debug messages
```

---

## Publish/Subscribe Topics

### 1. Device Status (`paket-pintar/device/esp32/status`)

**Direction:** ESP32 → Server/Web

**Published by:** ESP32 (every 10 seconds)

**Payload:**
```json
{
  "device_id": "ESP32_001",
  "device_name": "Paket Pintar Unit 1",
  "uptime_seconds": 3600,
  "wifi_signal_strength": -65,
  "free_ram_bytes": 524288,
  "temperature_celsius": 45.2,
  "status": "ready",
  "last_activity": "2026-01-10T10:30:45Z",
  "mac_address": "AA:BB:CC:DD:EE:FF"
}
```

**MQTT QoS:** 1 (At least once)

**Example:**
```bash
mosquitto_sub -h localhost -t "paket-pintar/device/esp32/status"
```

### 2. Device Commands (`paket-pintar/device/esp32/command`)

**Direction:** Server/Web → ESP32

**Subscribed by:** ESP32

**Payload Examples:**

**Play Audio:**
```json
{
  "command": "play_audio",
  "audio_url": "http://localhost:5000/static/audio/tts_abc123.mp3",
  "audio_format": "mp3",
  "request_id": "req_12345"
}
```

**Move Servo:**
```json
{
  "command": "servo_move",
  "angle": 90,
  "speed": 50,
  "request_id": "req_12346"
}
```

**Set Brightness:**
```json
{
  "command": "set_brightness",
  "brightness": 200,
  "request_id": "req_12347"
}
```

**Reboot Device:**
```json
{
  "command": "reboot",
  "delay_seconds": 5,
  "request_id": "req_12348"
}
```

**MQTT QoS:** 1

**Example - Send Command:**
```bash
mosquitto_pub -h localhost \
  -t "paket-pintar/device/esp32/command" \
  -m '{
    "command": "servo_move",
    "angle": 45,
    "request_id": "req_12346"
  }'
```

### 3. Server Response (`paket-pintar/device/server/response`)

**Direction:** Server → Web/ESP32

**Published by:** Flask backend after processing

**Payload:**
```json
{
  "request_id": "req_12345",
  "type": "chat_response",
  "content": "Machine learning adalah cabang kecerdasan buatan...",
  "model_used": "gemini-1.5-flash",
  "timestamp": "2026-01-10T10:30:45Z",
  "success": true
}
```

**MQTT QoS:** 1

### 4. Audio Stream Info (`paket-pintar/device/esp32/audio`)

**Direction:** Server → ESP32

**Payload:**
```json
{
  "action": "stream_start",
  "stream_id": "stream_12345",
  "duration_seconds": 3.2,
  "sample_rate": 16000,
  "bit_depth": 16,
  "format": "pcm",
  "tcp_port": 8888,
  "expected_bytes": 102400
}
```

### 5. Telemetry/Sensor Data (`paket-pintar/device/esp32/telemetry`)

**Direction:** ESP32 → Server

**Published by:** ESP32 (optional, sensor data)

**Payload:**
```json
{
  "device_id": "ESP32_001",
  "sensor_type": "DHT22",
  "temperature": 28.5,
  "humidity": 65.3,
  "timestamp": "2026-01-10T10:30:45Z"
}
```

### 6. System Health (`paket-pintar/system/health`)

**Direction:** Both directions

**Payload:**
```json
{
  "component": "mqtt_broker",
  "status": "ok",
  "uptime_seconds": 86400,
  "message_count": 15234,
  "connected_clients": 5,
  "timestamp": "2026-01-10T10:30:45Z"
}
```

### 7. Error Logging (`paket-pintar/device/server/error`)

**Direction:** Server → Web (for monitoring)

**Payload:**
```json
{
  "error_id": "err_67890",
  "component": "gemini_api",
  "message": "API rate limit exceeded",
  "severity": "warning",
  "timestamp": "2026-01-10T10:30:45Z"
}
```

---

## Message Payloads

### Request/Response Pattern

All command-response pairs use `request_id`:

**Server sends command:**
```json
{
  "command": "play_audio",
  "request_id": "req_abc123xyz",
  ...
}
```

**ESP32 acknowledges:**
```json
{
  "request_id": "req_abc123xyz",
  "status": "received",
  "timestamp": "2026-01-10T10:30:46Z"
}
```

**ESP32 sends result:**
```json
{
  "request_id": "req_abc123xyz",
  "status": "completed",
  "result": "Audio played successfully",
  "timestamp": "2026-01-10T10:30:48Z"
}
```

---

## Setup & Connection

### Prerequisites

- MQTT Broker running (Mosquitto)
- Network connectivity ESP32 ↔ Broker
- MQTT Client library on ESP32 (PubSubClient)

### 1. Start MQTT Broker (Docker)

```bash
cd paket-pintar-esp32/mqtt_broker
docker-compose up -d
```

**Check status:**
```bash
docker-compose logs -f mosquitto
```

### 2. Configure ESP32

**In `sketch.ino`:**

```cpp
// MQTT Configuration
const char* MQTT_BROKER = "192.168.1.100";
const int MQTT_PORT = 1883;
const char* MQTT_CLIENT_ID = "paket-pintar-esp32";
const char* MQTT_USER = "";
const char* MQTT_PASS = "";
```

### 3. Configure Flask Server

**In `.env`:**

```env
MQTT_BROKER=localhost
MQTT_PORT=1883
MQTT_USERNAME=
MQTT_PASSWORD=
```

### 4. Subscribe to Topics (Python)

```python
import paho.mqtt.client as mqtt
import json

def on_connect(client, userdata, flags, rc):
    print("Connected to MQTT broker")
    # Subscribe to device status
    client.subscribe("paket-pintar/device/esp32/status")

def on_message(client, userdata, msg):
    payload = json.loads(msg.payload)
    print(f"Topic: {msg.topic}")
    print(f"Payload: {payload}")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.connect("localhost", 1883, 60)
client.loop_forever()
```

---

## QoS Levels

| QoS | Name | Guarantee | Use Case |
|-----|------|----------|----------|
| **0** | At most once | Fire and forget | Status updates (non-critical) |
| **1** | At least once | Guaranteed delivery | Commands, important messages |
| **2** | Exactly once | Exactly one delivery | Financial/critical operations |

**Paket Pintar uses QoS 1** for reliability with commands and responses.

---

## Testing

### 1. Test MQTT Connection (Command Line)

```bash
# Subscribe to a topic
mosquitto_sub -h localhost -p 1883 -t "paket-pintar/#" -v

# In another terminal, publish a message
mosquitto_pub -h localhost -p 1883 \
  -t "paket-pintar/device/esp32/command" \
  -m '{"command": "servo_move", "angle": 45}'
```

### 2. Test with Python Script

```bash
python scripts/mqtt_test.py
```

Content of `scripts/mqtt_test.py`:

```python
#!/usr/bin/env python3
import paho.mqtt.client as mqtt
import json
import time

MQTT_BROKER = "localhost"
MQTT_PORT = 1883

def on_connect(client, userdata, flags, rc):
    print(f"[{time.strftime('%H:%M:%S')}] Connected (code: {rc})")
    client.subscribe("paket-pintar/#")

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload)
        print(f"[{time.strftime('%H:%M:%S')}] {msg.topic}")
        print(f"  → {json.dumps(payload, indent=2)}")
    except:
        print(f"[{time.strftime('%H:%M:%S')}] {msg.topic}: {msg.payload}")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message
client.connect(MQTT_BROKER, MQTT_PORT, 60)

print("Starting MQTT listener... (Ctrl+C to stop)")
client.loop_forever()
```

### 3. Test Server Publishing

```bash
# Start Flask server
python server/main.py

# In another terminal, test endpoint
curl -X POST http://localhost:5000/api/v1/chat \
  -H "Content-Type: application/json" \
  -d '{"message": "Halo"}'
```

Monitor MQTT messages in terminal running `mosquitto_sub`.

---

## Troubleshooting

### Issue: "Connection refused"

**Cause:** MQTT broker not running

**Solution:**
```bash
docker-compose -f mqtt_broker/docker-compose.yml up -d
docker ps  # Verify mosquitto is running
```

### Issue: "Cannot connect to MQTT_BROKER"

**Check:**
1. IP address is correct
2. Port 1883 is open (firewall)
3. Both devices on same network

**Verify:**
```bash
ping 192.168.1.100
telnet 192.168.1.100 1883
```

### Issue: No messages received on subscription

**Check:**
1. Topic name is exactly correct (case-sensitive)
2. ESP32 is publishing to correct topic
3. MQTT broker is running

**Debug:**
```bash
# Listen to all topics
mosquitto_sub -h localhost -t "#" -v
```

### Issue: High latency/delayed messages

**Improve:**
- Use QoS 1 instead of 0
- Reduce message frequency on ESP32
- Check network bandwidth
- Monitor broker with: `docker-compose logs mosquitto`

---

## Advanced Configuration

### Enable MQTT Authentication

**mosquitto.conf:**
```conf
allow_anonymous false
password_file /etc/mosquitto/passwd

listener 1883
protocol mqtt
```

**Create password file:**
```bash
mosquitto_passwd -c passwd username
# Enter password when prompted
```

**Update `.env`:**
```env
MQTT_USERNAME=username
MQTT_PASSWORD=password
```

### SSL/TLS Encryption

**mosquitto.conf:**
```conf
listener 8883
protocol mqtt
cafile /path/to/ca.crt
certfile /path/to/server.crt
keyfile /path/to/server.key
```

---

## See Also

- [Backend README.md](README.md) - Server setup
- [API_DOCUMENTATION.md](API_DOCUMENTATION.md) - REST API reference
- Main [README.md](../README.md) - System overview
- [ESP32 Sketch](../esp32/sketch.ino) - MQTT client implementation
