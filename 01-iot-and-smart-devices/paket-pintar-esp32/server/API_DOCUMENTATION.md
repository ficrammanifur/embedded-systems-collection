# 📚 API Reference - Paket Pintar Backend

**Complete Endpoint Documentation with Examples**

## Overview

The Paket Pintar server exposes REST API endpoints for audio processing, AI interaction, and device control via HTTP/JSON. All endpoints run on `http://SERVER_IP:5000/api/v1/`

**Base URL:** `http://localhost:5000/api/v1/`

---

## 📑 Endpoints Summary

| Method | Endpoint | Description | Auth |
|--------|----------|-------------|------|
| `GET` | `/health` | Server health check | ❌ No |
| `POST` | `/chat` | Send text query to Gemini | ✅ Yes |
| `POST` | `/tts` | Convert text to speech | ✅ Yes |
| `POST` | `/stt` | Convert speech to text | ✅ Yes |
| `POST` | `/audio/stream` | Stream PCM audio to ESP32 | ✅ Yes |
| `GET` | `/models` | List available Gemini models | ❌ No |

---

## 1️⃣ Health Check

### `GET /health`

Server status & information.

**Parameters:** None

**Response (200 OK):**
```json
{
  "status": "ok",
  "timestamp": "2026-01-10T10:30:45Z",
  "server_version": "1.0.0",
  "uptime_seconds": 3600,
  "mqtt_status": "connected",
  "gemini_ready": true
}
```

**cURL:**
```bash
curl http://localhost:5000/api/v1/health
```

**Python:**
```python
import requests

response = requests.get('http://localhost:5000/api/v1/health')
print(response.json())
```

**ESP32/Arduino:**
```cpp
#include <HTTPClient.h>

void checkServerHealth() {
  HTTPClient http;
  http.begin("http://192.168.1.100:5000/api/v1/health");
  int code = http.GET();
  
  if (code == 200) {
    String response = http.getString();
    Serial.println("Server: " + response);
  }
  http.end();
}
```

---

## 2️⃣ Chat / Gemini Query

### `POST /chat`

Send a text query to Gemini AI and get intelligent response.

**Request Body:**
```json
{
  "message": "Apa itu machine learning?",
  "context": "General knowledge question",
  "language": "id"
}
```

**Parameters:**

| Field | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `message` | string | ✅ Yes | - | Query text (max 5000 chars) |
| `context` | string | ❌ No | "chat" | Context for response personalization |
| `language` | string | ❌ No | "id" | Response language (id/en) |
| `stream` | boolean | ❌ No | false | Enable streaming response |

**Response (200 OK):**
```json
{
  "success": true,
  "request_id": "req_abc123xyz",
  "message": "Apa itu machine learning?",
  "response": "Machine learning adalah cabang kecerdasan buatan yang memungkinkan komputer belajar dari data tanpa diprogram secara eksplisit...",
  "model": "gemini-1.5-flash",
  "processing_time_ms": 1200,
  "tokens_used": {
    "input": 25,
    "output": 150
  }
}
```

**Error Response (400 Bad Request):**
```json
{
  "success": false,
  "error": "Invalid message format",
  "code": "INVALID_REQUEST"
}
```

**cURL:**
```bash
curl -X POST http://localhost:5000/api/v1/chat \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_API_KEY" \
  -d '{
    "message": "Apa itu machine learning?",
    "language": "id"
  }'
```

**Python:**
```python
import requests

api_key = "YOUR_API_KEY"
headers = {
    "Authorization": f"Bearer {api_key}",
    "Content-Type": "application/json"
}

payload = {
    "message": "Apa itu machine learning?",
    "language": "id"
}

response = requests.post(
    'http://localhost:5000/api/v1/chat',
    json=payload,
    headers=headers
)

print(response.json()['response'])
```

**JavaScript/Node.js:**
```javascript
const apiKey = "YOUR_API_KEY";

const response = await fetch('http://localhost:5000/api/v1/chat', {
  method: 'POST',
  headers: {
    'Authorization': `Bearer ${apiKey}`,
    'Content-Type': 'application/json'
  },
  body: JSON.stringify({
    message: "Apa itu machine learning?",
    language: "id"
  })
});

const data = await response.json();
console.log(data.response);
```

---

## 3️⃣ Text-to-Speech (TTS)

### `POST /tts`

Convert text to audio (MP3) using Google Text-to-Speech.

**Request Body:**
```json
{
  "text": "Halo, selamat datang di Paket Pintar",
  "language": "id",
  "speed": 1.0,
  "format": "mp3"
}
```

**Parameters:**

| Field | Type | Required | Default | Notes |
|-------|------|----------|---------|-------|
| `text` | string | ✅ Yes | - | Text to convert (max 5000 chars) |
| `language` | string | ❌ No | "id" | Language code (id/en/es/fr/etc) |
| `speed` | float | ❌ No | 1.0 | Speech speed (0.25-2.0) |
| `format` | string | ❌ No | "mp3" | Output format (mp3/wav/ogg) |

**Response (200 OK):**
```json
{
  "success": true,
  "audio_url": "http://localhost:5000/static/audio/tts_abc123xyz.mp3",
  "audio_path": "/static/audio/tts_abc123xyz.mp3",
  "duration_seconds": 3.2,
  "format": "mp3",
  "language": "id",
  "file_size_bytes": 51200
}
```

**cURL:**
```bash
curl -X POST http://localhost:5000/api/v1/tts \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_API_KEY" \
  -d '{
    "text": "Halo, selamat datang di Paket Pintar",
    "language": "id",
    "speed": 1.0
  }' \
  -o output.mp3
```

**Python:**
```python
import requests

api_key = "YOUR_API_KEY"
headers = {
    "Authorization": f"Bearer {api_key}",
    "Content-Type": "application/json"
}

payload = {
    "text": "Halo, selamat datang di Paket Pintar",
    "language": "id",
    "speed": 1.0
}

response = requests.post(
    'http://localhost:5000/api/v1/tts',
    json=payload,
    headers=headers
)

audio_url = response.json()['audio_url']
print(f"Audio URL: {audio_url}")

# Download audio
audio = requests.get(audio_url)
with open('speech.mp3', 'wb') as f:
    f.write(audio.content)
```

---

## 4️⃣ Speech-to-Text (STT)

### `POST /stt`

Convert audio file to text using Speech Recognition.

**Request:** multipart/form-data

**Parameters:**

| Field | Type | Required | Notes |
|-------|------|----------|-------|
| `audio` | file | ✅ Yes | WAV/MP3 file (max 25MB) |
| `language` | string | ❌ No | Language code (default: id) |

**Response (200 OK):**
```json
{
  "success": true,
  "text": "Halo, ini adalah tes speech to text",
  "confidence": 0.95,
  "language": "id",
  "duration_seconds": 2.5
}
```

**cURL:**
```bash
curl -X POST http://localhost:5000/api/v1/stt \
  -H "Authorization: Bearer YOUR_API_KEY" \
  -F "audio=@audio_sample.wav" \
  -F "language=id"
```

**Python:**
```python
import requests

api_key = "YOUR_API_KEY"
headers = {"Authorization": f"Bearer {api_key}"}

with open('audio.wav', 'rb') as f:
    files = {'audio': f}
    data = {'language': 'id'}
    
    response = requests.post(
        'http://localhost:5000/api/v1/stt',
        files=files,
        data=data,
        headers=headers
    )

text = response.json()['text']
print(f"Recognized: {text}")
```

---

## 5️⃣ Audio Stream to ESP32

### `POST /audio/stream`

Stream PCM audio directly to ESP32 via TCP connection.

**Request Body:**
```json
{
  "esp32_ip": "192.168.1.50",
  "esp32_port": 8888,
  "text": "Halo, selamat datang",
  "language": "id",
  "sample_rate": 16000,
  "bit_depth": 16
}
```

**Parameters:**

| Field | Type | Required | Notes |
|-------|------|----------|-------|
| `esp32_ip` | string | ✅ Yes | ESP32 IP address |
| `esp32_port` | int | ✅ Yes | ESP32 listening port (default: 8888) |
| `text` | string | ✅ Yes | Text to synthesize & stream |
| `language` | string | ❌ No | Language (default: id) |
| `sample_rate` | int | ❌ No | Sample rate (default: 16000) |
| `bit_depth` | int | ❌ No | Bit depth 16/24/32 (default: 16) |

**Response (200 OK):**
```json
{
  "success": true,
  "bytes_sent": 51200,
  "duration_seconds": 3.2,
  "esp32_ip": "192.168.1.50",
  "status": "Audio streamed successfully"
}
```

**cURL:**
```bash
curl -X POST http://localhost:5000/api/v1/audio/stream \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer YOUR_API_KEY" \
  -d '{
    "esp32_ip": "192.168.1.50",
    "esp32_port": 8888,
    "text": "Halo, selamat datang",
    "language": "id"
  }'
```

**Python:**
```python
import requests

api_key = "YOUR_API_KEY"
headers = {
    "Authorization": f"Bearer {api_key}",
    "Content-Type": "application/json"
}

payload = {
    "esp32_ip": "192.168.1.50",
    "esp32_port": 8888,
    "text": "Halo, selamat datang",
    "language": "id",
    "sample_rate": 16000
}

response = requests.post(
    'http://localhost:5000/api/v1/audio/stream',
    json=payload,
    headers=headers
)

result = response.json()
print(f"Bytes sent: {result['bytes_sent']}")
print(f"Status: {result['status']}")
```

---

## 6️⃣ Available Models

### `GET /models`

Get list of available Gemini models.

**Response (200 OK):**
```json
{
  "success": true,
  "available_models": [
    {
      "name": "gemini-1.5-flash",
      "display_name": "Gemini 1.5 Flash",
      "description": "Fast, lightweight model for quick responses",
      "capabilities": ["text", "vision", "audio"],
      "context_window": 1000000,
      "recommended": true
    },
    {
      "name": "gemini-1.5-pro",
      "display_name": "Gemini 1.5 Pro",
      "description": "Advanced model with superior reasoning",
      "capabilities": ["text", "vision", "audio"],
      "context_window": 2000000,
      "recommended": false
    }
  ],
  "default_model": "gemini-1.5-flash"
}
```

**cURL:**
```bash
curl http://localhost:5000/api/v1/models
```

---

## Error Handling

All error responses follow this format:

```json
{
  "success": false,
  "error": "Error description",
  "code": "ERROR_CODE",
  "details": {
    "field": "Additional information"
  },
  "timestamp": "2026-01-10T10:30:45Z"
}
```

**Common Error Codes:**

| Code | Status | Description |
|------|--------|-------------|
| `INVALID_REQUEST` | 400 | Missing/invalid parameters |
| `UNAUTHORIZED` | 401 | Missing/invalid API key |
| `FORBIDDEN` | 403 | Permission denied |
| `NOT_FOUND` | 404 | Resource not found |
| `RATE_LIMITED` | 429 | Too many requests |
| `INTERNAL_ERROR` | 500 | Server error |
| `SERVICE_UNAVAILABLE` | 503 | Service temporarily unavailable |

---

## Authentication

All endpoints (except `/health` and `/models`) require Bearer token authentication:

```bash
Authorization: Bearer YOUR_API_KEY
```

**Get API Key:**
1. Contact server administrator
2. Or generate in server configuration

---

## Rate Limiting

- **Free Tier:** 100 requests/hour
- **Premium:** Unlimited

Response headers:
```
X-RateLimit-Limit: 100
X-RateLimit-Remaining: 75
X-RateLimit-Reset: 1641818400
```

---

## See Also

- [Backend README.md](README.md) - Installation & setup
- [MQTT_GUIDE.md](MQTT_GUIDE.md) - MQTT integration
- Main [README.md](../README.md) - System overview
