import os
import uuid
import re
import socket
from dotenv import load_dotenv
from flask import Flask, render_template, request, jsonify, url_for
from gtts import gTTS
import google.generativeai as genai
import time
import wave
import speech_recognition as sr
from pydub import AudioSegment
from pydub.effects import normalize
import paho.mqtt.client as mqtt
from datetime import datetime

load_dotenv()

app = Flask(__name__, static_folder="static", template_folder="templates")

GEMINI_API_KEY = os.getenv("GEMINI_API_KEY", "")
MQTT_BROKER = os.getenv('MQTT_BROKER', 'localhost')
MQTT_PORT = int(os.getenv('MQTT_PORT', 1883))
MQTT_CLIENT_ID = 'FlaskServer'

# ===== ESP32 AUDIO TARGET =====
ESP32_AUDIO_HOST = os.getenv("ESP32_AUDIO_HOST", "192.168.1.22")  # GANTI IP ESP32 KAMU
ESP32_AUDIO_PORT = 3333

# Files
os.makedirs('static/audio', exist_ok=True)
INPUT_WAV = 'static/audio/input.wav'
TEMP_MP3 = 'static/audio/temp.mp3'
OUTPUT_WAV = 'static/audio/output.wav'

# MQTT Globals
mqtt_client = None
mqtt_connected = False
mqtt_last_log_time = 0
status_log = []

def on_mqtt_connect(client, userdata, flags, rc):
    global mqtt_connected, mqtt_last_log_time
    if rc == 0:
        was_connected = mqtt_connected
        mqtt_connected = True
        if not was_connected:  # Only log on first connect
            print("✅ MQTT Connected to Broker")
        client.subscribe("package/status")
    elif rc != 0:
        print(f"❌ MQTT Connect Failed: {rc}")

def on_mqtt_disconnect(client, userdata, rc):
    global mqtt_connected, mqtt_last_log_time
    current_time = time.time()
    # Only log if disconnected for more than 5 seconds
    if mqtt_connected and (current_time - mqtt_last_log_time) > 5:
        mqtt_connected = False
        mqtt_last_log_time = current_time
        print("⚠️ MQTT Disconnected")

def on_mqtt_message(client, userdata, msg):
    payload = msg.payload.decode()
    timestamp = datetime.now().strftime("%H:%M:%S")
    status_log.append(f"[{timestamp}] {payload}")
    if len(status_log) > 50:
        status_log.pop(0)
    print(f"[MQTT] {payload}")

# Initialize MQTT with error handling
def init_mqtt():
    global mqtt_client
    try:
        if mqtt_client is not None:
            return  # Already initialized
        
        mqtt_client = mqtt.Client(MQTT_CLIENT_ID)
        mqtt_client.on_connect = on_mqtt_connect
        mqtt_client.on_disconnect = on_mqtt_disconnect
        mqtt_client.on_message = on_mqtt_message
        mqtt_client.connect(MQTT_BROKER, MQTT_PORT, 60)
        mqtt_client.loop_start()
    except Exception as e:
        print(f"⚠️ MQTT initialization failed: {e}")
        mqtt_client = None

# Only initialize MQTT once
if mqtt_client is None:
    init_mqtt()

# ===== FUNGSI KIRIM AUDIO KE ESP32 =====
def send_pcm_to_esp32(raw_pcm: bytes):
    """Kirim raw PCM audio ke ESP32 speaker via TCP"""
    try:
        print(f"[AUDIO] Sending {len(raw_pcm)} bytes to ESP32 ({ESP32_AUDIO_HOST}:{ESP32_AUDIO_PORT})...")
        
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(10)  # timeout 10 detik
        sock.connect((ESP32_AUDIO_HOST, ESP32_AUDIO_PORT))
        
        # Kirim data dalam chunks
        CHUNK = 1024
        for i in range(0, len(raw_pcm), CHUNK):
            sock.sendall(raw_pcm[i:i+CHUNK])
        
        sock.close()
        print("[AUDIO] ✅ Audio sent to ESP32 speaker")
        return True
        
    except Exception as e:
        print(f"[AUDIO] ❌ ESP32 send error: {e}")
        return False

def strip_markdown(text):
    if not text:
        return ""
    text = re.sub(r'\*\*(.*?)\*\*', r'\1', text)
    text = re.sub(r'\*(.*?)\*', r'\1', text)
    text = re.sub(r'^[\*\-]\s+', '', text, flags=re.MULTILINE)
    text = re.sub(r'\n\s*\n', '\n', text)
    return text.strip()

def initialize_gemini():
    try:
        if not GEMINI_API_KEY:
            print("[AI] ⚠️ Warning: GEMINI_API_KEY not set.")
            return None, None
            
        genai.configure(api_key=GEMINI_API_KEY)
        
        # Coba model GRATIS yang masih available
        model_names = [
            'gemini-2.0-flash-exp',  # FREE
            'gemini-1.5-flash',       # FREE
            'gemini-1.5-flash-8b',    # FREE
            'models/gemini-2.0-flash-exp',
            'models/gemini-1.5-flash',
            'models/gemini-1.5-flash-8b',
        ]
        
        safety_settings = [
            {"category": genai.types.HarmCategory.HARM_CATEGORY_HARASSMENT, "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE},
            {"category": genai.types.HarmCategory.HARM_CATEGORY_HATE_SPEECH, "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE},
            {"category": genai.types.HarmCategory.HARM_CATEGORY_SEXUALLY_EXPLICIT, "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE},
            {"category": genai.types.HarmCategory.HARM_CATEGORY_DANGEROUS_CONTENT, "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE},
        ]
        
        for model_name in model_names:
            try:
                test_model = genai.GenerativeModel(
                    model_name,
                    system_instruction="Kamu adalah asisten paket pintar. Respons ringkas, ramah, dalam bahasa Indonesia.",
                    safety_settings=safety_settings
                )
                
                # Test dengan prompt sangat sederhana untuk hemat quota
                test_response = test_model.generate_content(
                    "Hi", 
                    generation_config=genai.types.GenerationConfig(max_output_tokens=5)
                )
                print(f"[AI] ✅ Successfully initialized with model: {model_name}")
                return test_model, model_name
                
            except Exception as model_error:
                error_str = str(model_error).lower()
                if "quota" in error_str or "429" in str(model_error):
                    # Don't log quota errors anymore - too spammy
                    continue
                elif "404" in str(model_error):
                    # Model not found - try next
                    continue
                else:
                    print(f"[AI] ❌ Error with {model_name}: {str(model_error)[:80]}")
                continue
        
        print("[AI] ❌ All Gemini models unavailable (quota exceeded)")
        print("[AI] 💡 Solusi:")
        print("    1. Tunggu 24 jam untuk reset quota")
        print("    2. Atau buat API key baru di https://aistudio.google.com/apikey")
        return None, None
        
    except Exception as e:
        print(f"[AI] ❌ Error configuring Gemini API: {e}")
        return None, None

model, model_name = initialize_gemini()

def ensure_model_available():
    global model, model_name
    if model is None:
        print("[AI] Attempting to reinitialize Gemini AI...")
        model, model_name = initialize_gemini()
    return model is not None

def get_user_id():
    data = request.get_json() or {}
    user_id = str(data.get("user_id") or "").strip()
    if not user_id:
        user_id = "anonymous"
    return user_id

@app.route("/", methods=["GET"])
def index():
    return jsonify({
        "status": "ok",
        "endpoints": {
            "/chat": "POST - Chat with Gemini",
            "/upload_audio": "POST - Upload audio for STT + AI response",
            "/get_audio": "GET - Get TTS audio response",
            "/boot_tts": "GET - Get boot message audio",
            "/health": "GET - Health check",
            "/status": "GET - MQTT status log"
        },
        "ai_model": model_name if model_name else "unavailable",
        "esp32_target": f"{ESP32_AUDIO_HOST}:{ESP32_AUDIO_PORT}"
    }), 200

@app.route("/chat", methods=["POST"])
def chat():
    global model, model_name
    try:
        data = request.get_json(force=True) or {}
        user_id = get_user_id()
        message = str(data.get("message") or data.get("transcript") or "").strip()
        input_type = data.get("input_type", "text")
        
        print(f"[AI] /chat: user={user_id}, type={input_type}, msg_len={len(message)}")
        
        if not GEMINI_API_KEY:
            return jsonify({"error": "GEMINI_API_KEY not configured"}), 500
        
        if not message:
            return jsonify({"error": "Message is empty"}), 400
        
        if not ensure_model_available():
            return jsonify({"error": "AI service tidak tersedia"}), 503
        
        system_prompt = f"""
Kamu adalah asisten virtual yang membantu pengguna dengan pertanyaan apa pun.
Pertanyaan pengguna: {message}
Jawab dalam bahasa Indonesia, ringkas, dan helpful.
"""
        
        # Generate response with retries
        max_retries = 3
        ai_text = None
        
        for attempt in range(max_retries):
            try:
                response = model.generate_content(
                    system_prompt,
                    generation_config=genai.types.GenerationConfig(
                        temperature=0.7,
                        max_output_tokens=500
                    )
                )
                
                if hasattr(response, 'candidates') and response.candidates:
                    candidate = response.candidates[0]
                    finish_reason = getattr(candidate, 'finish_reason', None)
                    
                    if finish_reason == 2:  # SAFETY
                        print(f"[AI] Safety block: {finish_reason}")
                        raise ValueError(f"Safety block: {finish_reason}")
                
                ai_text = response.text.strip()
                if ai_text:
                    print(f"[AI] Response on attempt {attempt + 1}")
                    break
                else:
                    raise ValueError("Empty response")
                    
            except ValueError as ve:
                if "finish_reason" in str(ve):
                    system_prompt = f"Jawab singkat dan netral: {message}"
                    continue
                raise
                
            except Exception as gemini_error:
                print(f"[AI] Gemini error attempt {attempt + 1}: {type(gemini_error).__name__}: {str(gemini_error)[:100]}")
                if attempt == max_retries - 1:
                    model, model_name = initialize_gemini()
                    ai_text = "Maaf, saya mengalami kendala sementara. Coba lagi nanti!"
                time.sleep(1)
        
        if not ai_text:
            return jsonify({"error": "Gagal generate response"}), 500
        
        # TTS
        audio_url = None
        if ai_text:
            clean_text = strip_markdown(ai_text)
            print(f"[AI] Original: {ai_text[:50]}...")
            print(f"[AI] Clean for TTS: {clean_text[:50]}...")
            
            audio_dir = os.path.join(app.static_folder, "audio")
            os.makedirs(audio_dir, exist_ok=True)
            
            audio_filename = f"{uuid.uuid4().hex}.mp3"
            audio_path = os.path.join(audio_dir, audio_filename)
            
            try:
                # Generate TTS
                tts = gTTS(text=clean_text, lang="id", slow=False)
                tts.save(audio_path)
                
                # === CONVERT MP3 → PCM 16kHz MONO ===
                audio = AudioSegment.from_mp3(audio_path)
                audio = audio.set_frame_rate(16000).set_channels(1)
                audio = normalize(audio)
                raw_pcm = audio.raw_data  # int16 little-endian
                
                # === KIRIM KE ESP32 ===
                send_pcm_to_esp32(raw_pcm)
                
                # Generate web audio URL
                audio_url = url_for("static", filename=f"audio/{audio_filename}")
                print(f"[AI] TTS: {audio_url}")
                
            except Exception as e:
                print(f"[AI] gTTS error: {e}")
        
        return jsonify({
            "text": ai_text,
            "audio_url": audio_url,
            "model_used": model_name,
        }), 200
        
    except Exception as e:
        print(f"[AI] /chat error: {e}")
        return jsonify({"error": "Internal server error"}), 500

@app.route("/health", methods=["GET"])
def health():
    ai_status = ensure_model_available()
    return jsonify({
        "status": "ok" if ai_status else "degraded",
        "ai_model": model_name if model_name else "unavailable",
        "mqtt_connected": mqtt_connected,
        "timestamp": time.strftime("%Y-%m-%d %H:%M:%S")
    }), 200

@app.route("/list-models", methods=["GET"])
def list_models():
    try:
        if not GEMINI_API_KEY:
            return jsonify({"error": "API key not set"}), 500
        
        genai.configure(api_key=GEMINI_API_KEY)
        models = []
        
        for m in genai.list_models():
            if 'gemini' in m.name.lower():
                models.append({
                    "name": m.name,
                    "display_name": getattr(m, "display_name", "N/A"),
                    "description": getattr(m, "description", "N/A")
                })
        
        return jsonify({"models": models, "count": len(models)}), 200
        
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/upload_audio', methods=['POST'])
def upload_audio():
    global model, model_name
    
    raw_pcm = request.get_data()
    
    with wave.open(INPUT_WAV, 'wb') as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(16000)
        wf.writeframes(raw_pcm)
    
    print(f"[STT] Received: {len(raw_pcm)} bytes")
    
    # STT
    recognizer = sr.Recognizer()
    with sr.AudioFile(INPUT_WAV) as source:
        audio_data = recognizer.record(source)
    
    try:
        transcribed = recognizer.recognize_google(audio_data, language='id-ID')
        print(f"[STT] Transcribed: '{transcribed}'")
    except Exception as e:
        print(f"[STT] Recognition failed: {e}")
        transcribed = "Maaf, tidak jelas."
    
    # Wake word check - DETEKSI LEBIH FLEKSIBEL
    transcribed_lower = transcribed.lower()
    wake_words = ["halo paket", "hai paket", "hello paket", "hei paket"]
    is_wake_word = any(wake in transcribed_lower for wake in wake_words)
    
    if is_wake_word:
        response_text = "Ya, saya di sini! Apa yang bisa saya bantu?"
        print(f"[WAKE] ✅ Wake word detected in: '{transcribed}'")
    else:
        print(f"[AI] Processing query: '{transcribed}'")
        
        # === FALLBACK JIKA GEMINI UNAVAILABLE ===
        if not ensure_model_available():
            print("[AI] ⚠️ Gemini unavailable - using fallback responses")
            
            # Simple keyword-based responses
            if "nama" in transcribed_lower or "siapa" in transcribed_lower:
                response_text = "Saya adalah paket pintar, asisten virtual Anda!"
            elif "apa kabar" in transcribed_lower or "kabar" in transcribed_lower:
                response_text = "Kabar saya baik, terima kasih! Bagaimana dengan Anda?"
            elif "halo" in transcribed_lower or "hai" in transcribed_lower:
                response_text = "Halo! Ada yang bisa saya bantu?"
            elif "terima kasih" in transcribed_lower or "thanks" in transcribed_lower:
                response_text = "Sama-sama! Senang bisa membantu."
            elif "selamat" in transcribed_lower:
                response_text = "Selamat juga! Semoga hari Anda menyenangkan."
            else:
                response_text = f"Maaf, AI sedang tidak tersedia. Anda mengatakan: {transcribed}"
                
        else:
            # Gunakan Gemini jika available
            try:
                response = model.generate_content(
                    transcribed,
                    generation_config=genai.types.GenerationConfig(
                        temperature=0.7,
                        max_output_tokens=300
                    )
                )
                response_text = response.text.strip()
                print(f"[AI] Gemini response: {response_text[:100]}...")
                
                if "nama" in transcribed_lower or "siapa" in transcribed_lower:
                    if mqtt_client:
                        mqtt_client.publish('package/chat', 'ask_name')
                    
            except Exception as e:
                print(f"[AI] Error: {e}")
                response_text = "Maaf, terjadi error saat memproses permintaan Anda."
    
    # TTS
    try:
        tts = gTTS(response_text, lang='id', slow=False)
        tts.save(TEMP_MP3)
        
        audio = AudioSegment.from_mp3(TEMP_MP3)
        audio = audio.set_frame_rate(16000).set_channels(1)
        audio = normalize(audio)
        
        raw_output = audio.raw_data
        
        # === KIRIM KE ESP32 ===
        send_pcm_to_esp32(raw_output)
        
        # Save full WAV
        with wave.open(OUTPUT_WAV, 'wb') as wf:
            wf.setnchannels(1)
            wf.setsampwidth(2)
            wf.setframerate(16000)
            wf.writeframes(raw_output)
        
        print(f"[TTS] Generated: {len(raw_output)} bytes")
        
    except Exception as e:
        print(f"[TTS] Error: {e}")
    
    # Clean files
    try:
        os.remove(INPUT_WAV)
        os.remove(TEMP_MP3)
    except OSError as e:
        print(f"[CLEAN] File error: {e}")
    
    return '', 200

@app.route('/get_audio', methods=['GET'])
def get_audio():
    if os.path.exists(OUTPUT_WAV):
        with open(OUTPUT_WAV, 'rb') as f:
            data = f.read()
        
        raw_pcm = data[44:]
        
        try:
            os.remove(OUTPUT_WAV)
        except OSError as e:
            print(f"[CLEAN] Remove output error: {e}")
        
        return raw_pcm, 200, {'Content-Type': 'application/octet-stream'}
    
    return b'', 404

@app.route('/status', methods=['GET'])
def get_status():
    return jsonify({'statuses': status_log})

@app.route('/command', methods=['POST'])
def send_command():
    data = request.json
    cmd = data.get('command', '')
    payload = cmd
    
    if cmd == 'name':
        name = data.get('name', '')
        payload = f'name:{name}'
    
    if mqtt_client:
        mqtt_client.publish('package/chat', payload)
        print(f"[MQTT] Command Published: {payload}")
    
    return jsonify({'success': True})

@app.route('/boot_tts', methods=['GET'])
def boot_tts():
    response_text = "Sistem aktif. Halo, paket pintar siap mendengar!"
    
    try:
        tts = gTTS(response_text, lang='id', slow=False)
        tts.save(TEMP_MP3)
        
        audio = AudioSegment.from_mp3(TEMP_MP3)
        audio = audio.set_frame_rate(16000).set_channels(1)
        audio.export(OUTPUT_WAV, format='wav')
        
        raw_output = audio.raw_data[44:]  # Raw PCM
        
        # === KIRIM KE ESP32 ===
        send_pcm_to_esp32(raw_output)
        
        try:
            os.remove(TEMP_MP3)
            os.remove(OUTPUT_WAV)
        except OSError as e:
            print(f"[BOOT] Clean error: {e}")
        
        return raw_output, 200, {'Content-Type': 'application/octet-stream'}
    except Exception as e:
        print(f"[BOOT] Error: {e}")
        return b'', 500

if __name__ == "__main__":
    port = int(os.getenv("PORT", "5000"))
    host = "0.0.0.0"
    
    print("\n" + "="*60)
    print("   ESP32 PAKET PINTAR - FLASK SERVER")
    print("="*60)
    print(f"🌐 Starting Flask on http://{host}:{port}")
    print(f"🔊 ESP32 target: {ESP32_AUDIO_HOST}:{ESP32_AUDIO_PORT}")
    
    if model and model_name:
        print(f"🤖 Gemini ready with model: {model_name}")
    else:
        print("⚠️  Warning: Gemini unavailable (check quota)")
    
    if mqtt_client:
        print(f"📡 MQTT broker: {MQTT_BROKER}:{MQTT_PORT}")
    else:
        print("⚠️  Warning: MQTT unavailable")
    
    print("="*60 + "\n")
    
    app.run(host=host, port=port, debug=True, use_reloader=True)
