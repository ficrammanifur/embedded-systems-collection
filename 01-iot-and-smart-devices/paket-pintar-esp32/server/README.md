# 🖥️ Backend Server - Paket Pintar ESP32

**Software Setup & Installation Guide**

## 📋 Table of Contents

- [Prerequisites](#prerequisites)
- [Installation](#installation)
- [Configuration](#configuration)
- [Running the Server](#running-the-server)
- [Project Structure](#project-structure)
- [Environment Variables](#environment-variables)
- [Dependencies](#dependencies)
- [Troubleshooting](#troubleshooting)

---

## Prerequisites

**System Requirements:**
- Python 3.9 or higher
- pip package manager
- Virtual environment (venv or virtualenv)
- 2GB free disk space
- Linux/macOS/Windows with SSH access (for remote deployment)

**API & Services:**
- Google Gemini API key ([Get one](https://ai.google.dev/))
- MQTT Broker running (Mosquitto, see [MQTT_GUIDE.md](MQTT_GUIDE.md))
- Internet connection for AI requests

**Recommended:**
- Docker & Docker Compose (for MQTT broker)
- Git for version control
- Postman or cURL for API testing

---

## Installation

### 1. Clone Repository

```bash
git clone https://github.com/ficrammanifur/paket-pintar-esp32.git
cd paket-pintar-esp32/server
```

### 2. Create Virtual Environment

```bash
# macOS/Linux
python3 -m venv venv
source venv/bin/activate

# Windows
python -m venv venv
venv\Scripts\activate
```

### 3. Install Dependencies

```bash
pip install --upgrade pip
pip install -r requirements.txt
```

### 4. Verify Installation

```bash
python -c "import flask; import google.generativeai; import paho.mqtt; print('✅ All dependencies installed successfully!')"
```

---

## Configuration

### 1. Environment Variables

Create a `.env` file in `server/` directory:

```bash
cp .env.example .env
```

Or create manually:

```env
# Google Gemini AI
GEMINI_API_KEY=your_gemini_api_key_here

# MQTT Configuration
MQTT_BROKER=localhost
MQTT_PORT=1883
MQTT_USERNAME=
MQTT_PASSWORD=

# Flask Configuration
FLASK_ENV=development
FLASK_DEBUG=True
SECRET_KEY=your_secret_key_here

# Server Configuration
SERVER_IP=0.0.0.0
SERVER_PORT=5000

# Audio Configuration
SAMPLE_RATE=16000
AUDIO_CHUNK_SIZE=4096
```

### 2. Create `.env` File

```bash
# Using nano editor
nano .env

# Paste configuration above and save (Ctrl+O, Enter, Ctrl+X)
```

### 3. Get Google Gemini API Key

1. Visit [Google AI Studio](https://aistudio.google.com/app/apikey)
2. Click "Create API Key"
3. Copy the key
4. Paste into `.env` file as `GEMINI_API_KEY`

### 4. Configure MQTT Connection

For **Local MQTT** (Docker):

```env
MQTT_BROKER=localhost
MQTT_PORT=1883
MQTT_USERNAME=mosquitto
MQTT_PASSWORD=mosquitto
```

For **Mosquitto Cloud** or **Public Broker**:

```env
MQTT_BROKER=test.mosquitto.org
MQTT_PORT=1883
MQTT_USERNAME=
MQTT_PASSWORD=
```

See [MQTT_GUIDE.md](MQTT_GUIDE.md) for detailed setup.

---

## Running the Server

### Option 1: Direct Python Execution

```bash
python main.py
```

**Expected Output:**
```
[2026-01-10 10:30:45] Loading environment variables...
[2026-01-10 10:30:46] Initializing Gemini AI...
[2026-01-10 10:30:47] Starting Flask server on http://0.0.0.0:5000
[2026-01-10 10:30:48] Connecting to MQTT broker...
[2026-01-10 10:30:49] ✅ Server ready! Listening for connections...
```

### Option 2: Using Gunicorn (Production)

```bash
# Install gunicorn
pip install gunicorn

# Run with 4 workers
gunicorn -w 4 -b 0.0.0.0:5000 app:app
```

### Option 3: Using Docker

```bash
# Build Docker image
docker build -t paket-pintar-server .

# Run container
docker run -p 5000:5000 \
  -e GEMINI_API_KEY=your_key \
  -e MQTT_BROKER=mqtt \
  paket-pintar-server
```

---

## Project Structure

```
server/
├── app.py                   # Flask main application & API endpoints
├── main.py                  # Server entry point & initialization
├── requirements.txt         # Python dependencies
├── .env                     # Environment variables (create manually)
├── .env.example             # Example configuration
│
├── gemini/                  # Google Gemini AI Module
│   ├── __init__.py
│   ├── client.py            # Gemini API client wrapper
│   ├── prompts.py           # System prompts & templates
│   ├── cek_api.py           # API key validation utility
│   ├── cek_model.py         # Model availability checker
│   └── test_gemini.py       # Gemini testing script
│
├── audio/                   # Audio Processing Module
│   ├── __init__.py
│   ├── tts.py               # Text-to-Speech (gTTS wrapper)
│   ├── stt.py               # Speech-to-Text processing
│   └── converter.py         # Audio format conversion (pydub)
│
├── mqtt/                    # MQTT Module
│   ├── __init__.py
│   ├── client.py            # MQTT client wrapper
│   └── topics.py            # Topic definitions & schemas
│
├── static/                  # Static Files
│   ├── audio/               # Temporary TTS audio files
│   └── logs/                # Application logs
│
├── tests/                   # Test Suite
│   ├── test_api.py
│   ├── test_gemini.py
│   └── test_mqtt.py
│
└── utils/                   # Utility Functions
    ├── logger.py            # Logging configuration
    └── helpers.py           # Helper functions
```

---

## Environment Variables

| Variable | Required | Default | Description |
|----------|----------|---------|-------------|
| `GEMINI_API_KEY` | ✅ Yes | - | Google Gemini API key |
| `MQTT_BROKER` | ✅ Yes | localhost | MQTT broker address |
| `MQTT_PORT` | ✅ Yes | 1883 | MQTT port |
| `MQTT_USERNAME` | ❌ No | - | MQTT username (if auth) |
| `MQTT_PASSWORD` | ❌ No | - | MQTT password (if auth) |
| `FLASK_ENV` | ✅ Yes | development | Flask environment |
| `FLASK_DEBUG` | ❌ No | True | Enable Flask debug mode |
| `SERVER_IP` | ✅ Yes | 0.0.0.0 | Server bind address |
| `SERVER_PORT` | ✅ Yes | 5000 | Server port |
| `SAMPLE_RATE` | ❌ No | 16000 | Audio sample rate (Hz) |
| `AUDIO_CHUNK_SIZE` | ❌ No | 4096 | Audio chunk size (bytes) |

---

## Dependencies

**Core Dependencies:**

```
Flask==3.0.3                          # Web framework
python-dotenv==1.0.1                  # Environment variable loading
google-generativeai==0.8.6            # Google Gemini API
gTTS==2.5.3                           # Google Text-to-Speech
paho-mqtt==1.6.1                      # MQTT client
speechrecognition==3.10.0             # Speech-to-Text
pydub==0.25.1                         # Audio processing
```

**Optional Dependencies for Production:**

```bash
# WSGI Server
gunicorn==21.2.0

# Database (for future expansion)
SQLAlchemy==2.0.23
psycopg2-binary==2.9.9

# Monitoring & Logging
python-json-logger==2.0.7
sentry-sdk==1.40.0
```

Install optional:
```bash
pip install gunicorn==21.2.0 SQLAlchemy==2.0.23
```

---

## Troubleshooting

### Issue: `ModuleNotFoundError: No module named 'flask'`

**Solution:**
```bash
source venv/bin/activate  # Activate virtual environment first
pip install -r requirements.txt
```

### Issue: MQTT Connection Failed

**Check:**
1. MQTT broker is running: `docker-compose up -d` (if using Docker)
2. MQTT credentials in `.env` are correct
3. Firewall allows port 1883

**Verify connectivity:**
```bash
python -c "
from paho import mqtt
client = mqtt.client.Client()
client.connect('localhost', 1883, 60)
print('✅ MQTT connected successfully!')
"
```

### Issue: Gemini API Error (401 Unauthorized)

**Solution:**
1. Verify API key in `.env` is correct
2. Check Google Cloud Console for API quota limits
3. Regenerate API key: [Google AI Studio](https://aistudio.google.com/app/apikey)

Test API key:
```bash
python gemini/cek_api.py
```

### Issue: Audio File Not Playing on ESP32

**Check:**
1. Sample rate matches (16000 Hz)
2. Audio format is PCM (16-bit)
3. ESP32 has enough free RAM (min 512KB)
4. Speaker is properly connected & powered

### Issue: High Latency / Slow Response

**Solutions:**
- Use production WSGI server: `gunicorn -w 4 -b 0.0.0.0:5000 app:app`
- Optimize Gemini model selection in `gemini/client.py`
- Reduce audio chunk size in `.env`
- Add Redis caching for frequent requests

---

## Testing the Server

### 1. Test Flask API

```bash
curl http://localhost:5000/health
```

Expected response:
```json
{"status": "ok", "timestamp": "2026-01-10T10:30:00"}
```

### 2. Test Gemini AI

```bash
python gemini/test_gemini.py
```

### 3. Test Text-to-Speech

```bash
curl -X POST http://localhost:5000/tts \
  -H "Content-Type: application/json" \
  -d '{"text": "Halo, ini tes text to speech"}'
```

### 4. Test MQTT Connection

```bash
python -m paho.mqtt.publish -h localhost -p 1883 -t "test/topic" -m "Hello MQTT"
```

---

## Next Steps

- See [API_DOCUMENTATION.md](API_DOCUMENTATION.md) for complete API reference
- See [MQTT_GUIDE.md](MQTT_GUIDE.md) for MQTT integration
- See parent [README.md](../README.md) for system architecture overview
