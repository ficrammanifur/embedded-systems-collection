import os
import uuid
import re  # Untuk regex strip Markdown
from dotenv import load_dotenv
from flask import Flask, render_template, request, jsonify, url_for
from gtts import gTTS
import google.generativeai as genai
import time  # Untuk sleep di retry
import wave
import speech_recognition as sr
from pydub import AudioSegment
from pydub.effects import normalize
import paho.mqtt.client as mqtt
from datetime import datetime
import json

load_dotenv()

app = Flask(
    __name__,
    static_folder="static",
    template_folder="templates",
)

GEMINI_API_KEY = os.getenv("GEMINI_API_KEY", "")
MQTT_BROKER = os.getenv('MQTT_BROKER', 'localhost')
MQTT_PORT = int(os.getenv('MQTT_PORT', 1883))
MQTT_CLIENT_ID = 'FlaskServer'

# Files
os.makedirs('static/audio', exist_ok=True)
INPUT_WAV = 'static/audio/input.wav'
TEMP_MP3 = 'static/audio/temp.mp3'
OUTPUT_WAV = 'static/audio/output.wav'

# MQTT Globals
mqtt_client = mqtt.Client(MQTT_CLIENT_ID)
status_log = []

def on_mqtt_connect(client, userdata, flags, rc):
    if rc == 0:
        print("MQTT Connected to Broker")
        client.subscribe("package/status")
    else:
        print(f"MQTT Connect Failed: {rc}")

def on_mqtt_message(client, userdata, msg):
    payload = msg.payload.decode()
    timestamp = datetime.now().strftime("%H:%M:%S")
    status_log.append(f"[{timestamp}] {payload}")
    if len(status_log) > 50:
        status_log.pop(0)
    print(f"MQTT Status: {payload}")

mqtt_client.on_connect = on_mqtt_connect
mqtt_client.on_message = on_mqtt_message
mqtt_client.connect(MQTT_BROKER, MQTT_PORT, 60)
mqtt_client.loop_start()

# Fungsi untuk strip Markdown agar TTS natural
def strip_markdown(text):
    """Strip Markdown formatting untuk TTS (remove bold, italic, lists, dll.)."""
    if not text:
        return ""
    # Remove bold **text**
    text = re.sub(r'\*\*(.*?)\*\*', r'\1', text)
    # Remove italic *text* (non-greedy)
    text = re.sub(r'\*(.*?)\*', r'\1', text)
    # Remove list bullets * or -
    text = re.sub(r'^[\*\-]\s+', '', text, flags=re.MULTILINE)
    # Remove extra newlines/whitespace
    text = re.sub(r'\n\s*\n', '\n', text)
    # Strip leading/trailing spaces
    return text.strip()

# Configure Gemini AI with fallback models
def initialize_gemini():
    """Initialize Gemini AI with multiple model fallbacks."""
    try:
        if not GEMINI_API_KEY:
            print("[AI] Warning: GEMINI_API_KEY not set.")
            return None, None
        
        genai.configure(api_key=GEMINI_API_KEY)
        
        # Updated model list for January 2026 (prioritize 2.5 series)
        model_names = [
            'gemini-2.5-flash', 'gemini-2.5-pro', 'gemini-1.5-flash-latest', 'gemini-1.5-pro',
            'gemini-2.0-flash-exp', 'gemini-pro',
            'models/gemini-2.5-flash', 'models/gemini-2.5-pro', 'models/gemini-1.5-flash', 'models/gemini-1.5-pro'
        ]
        
        available_models = []
        try:
            for model in genai.list_models():
                if 'gemini' in model.name.lower():
                    available_models.append(model.name)
                    print(f"[AI] Available model: {model.name}")
        except Exception as e:
            print(f"[AI] Warning: Could not list models: {e}")
        
        for model_name in model_names:
            try:
                # Handle 'models/' prefix
                if available_models and model_name not in available_models:
                    full_model_name = f"models/{model_name}" if not model_name.startswith('models/') else model_name
                    if full_model_name not in available_models:
                        continue
                    model_name = full_model_name
                
                # Safety settings BLOCK_NONE
                safety_settings = [
                    {
                        "category": genai.types.HarmCategory.HARM_CATEGORY_HARASSMENT,
                        "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE,
                    },
                    {
                        "category": genai.types.HarmCategory.HARM_CATEGORY_HATE_SPEECH,
                        "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE,
                    },
                    {
                        "category": genai.types.HarmCategory.HARM_CATEGORY_SEXUALLY_EXPLICIT,
                        "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE,
                    },
                    {
                        "category": genai.types.HarmCategory.HARM_CATEGORY_DANGEROUS_CONTENT,
                        "threshold": genai.types.HarmBlockThreshold.BLOCK_NONE,
                    },
                ]
                
                test_model = genai.GenerativeModel(
                    model_name,
                    system_instruction=(
                        "Kamu adalah asisten paket pintar. Respons ringkas, ramah, dalam bahasa Indonesia."
                    ),
                    safety_settings=safety_settings
                )
                test_response = test_model.generate_content("Halo")
                print(f"[AI] Successfully initialized Gemini AI with model: {model_name}")
                return test_model, model_name
                
            except Exception as model_error:
                print(f"[AI] Failed to initialize model {model_name}: {model_error}")
                continue
        
        print("[AI] No working Gemini model found")
        return None, None
        
    except Exception as e:
        print(f"[AI] Error configuring Gemini API: {e}")
        return None, None

# Initialize Gemini AI
model, model_name = initialize_gemini()

# Helper function to check model availability
def ensure_model_available():
    """Ensure model is available, reinitialize if necessary."""
    global model, model_name
    if model is None:
        print("[AI] Attempting to reinitialize Gemini AI...")
        model, model_name = initialize_gemini()
    return model is not None

# Persist user_id
def get_user_id():
    data = request.get_json() or {}
    user_id = str(data.get("user_id") or "").strip()
    if not user_id:
        user_id = "anonymous"
    return user_id

@app.route("/", methods=["GET"])
def index():
    # Build static asset URLs
    listen_url = url_for("static", filename="assets/listen.gif")
    thinking_url = url_for("static", filename="assets/thinking.gif")
    speaking_url = url_for("static", filename="assets/speaking.gif")
    style_url = url_for("static", filename="style.css")
    main_js_url = url_for("static", filename="main.js")
    return render_template(
        "index.html",
        listen_url=listen_url,
        thinking_url=thinking_url,
        speaking_url=speaking_url,
        style_url=style_url,
        main_js_url=main_js_url,
    )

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
                print(f"[AI] Gemini error attempt {attempt + 1}: {type(gemini_error).__name__}: {str(gemini_error)}")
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
                tts = gTTS(text=clean_text, lang="id", slow=False)
                tts.save(audio_path)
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
    
    print(f"Received: {len(raw_pcm)} bytes")
    
    # STT
    recognizer = sr.Recognizer()
    with sr.AudioFile(INPUT_WAV) as source:
        audio_data = recognizer.record(source)
    
    try:
        transcribed = recognizer.recognize_google(audio_data, language='id-ID')
        print(f"STT: {transcribed}")
    except:
        transcribed = "Maaf, tidak jelas."
    
    # Wake word check
    if "halo paket" in transcribed.lower():
        response_text = "Ya, saya di sini! Apa yang bisa saya bantu?"
        print("[WAKE] Wake word detected!")
    else:
        if not ensure_model_available():
            response_text = "Maaf, AI tidak tersedia."
        else:
            try:
                response = model.generate_content(transcribed)
                response_text = response.text.strip()
                print(f"Gemini: {response_text}")
                
                if "nama" in transcribed.lower() or "siapa" in transcribed.lower():
                    mqtt_client.publish('package/chat', 'ask_name')
            except Exception as e:
                response_text = "Maaf, error AI."
                print(e)
    
    # TTS
    tts = gTTS(response_text, lang='id', slow=False)
    tts.save(TEMP_MP3)
    
    audio = AudioSegment.from_mp3(TEMP_MP3)
    audio = audio.set_frame_rate(16000).set_channels(1)
    audio = normalize(audio)
    audio.export(OUTPUT_WAV, format='wav')
    raw_output = audio.raw_data
    
    os.remove(INPUT_WAV)
    os.remove(TEMP_MP3)
    
    # Save full WAV
    with wave.open(OUTPUT_WAV, 'wb') as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(16000)
        wf.writeframes(raw_output)
    
    print(f"TTS: {len(raw_output)} bytes")
    return '', 200

@app.route('/get_audio', methods=['GET'])
def get_audio():
    if os.path.exists(OUTPUT_WAV):
        with open(OUTPUT_WAV, 'rb') as f:
            data = f.read()
        raw_pcm = data[44:]
        os.remove(OUTPUT_WAV)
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
    mqtt_client.publish('package/chat', payload)
    print(f"Command Published: {payload}")
    return jsonify({'success': True})

@app.route('/boot_tts', methods=['GET'])
def boot_tts():
    response_text = "Sistem aktif. Halo, paket pintar siap mendengar!"
    tts = gTTS(response_text, lang='id', slow=False)
    tts.save(TEMP_MP3)
    
    audio = AudioSegment.from_mp3(TEMP_MP3)
    audio = audio.set_frame_rate(16000).set_channels(1)
    audio.export(OUTPUT_WAV, format='wav')
    raw_output = audio.raw_data[44:]  # Raw PCM
    
    os.remove(TEMP_MP3)
    os.remove(OUTPUT_WAV)
    
    return raw_output, 200, {'Content-Type': 'application/octet-stream'}

if __name__ == "__main__":
    port = int(os.getenv("PORT", "5000"))
    host = "0.0.0.0"
    print(f"[AI] Starting Flask on http://{host}:{port}")
    if model and model_name:
        print(f"[AI] Gemini ready with model: {model_name}")
    else:
        print("[AI] Warning: Gemini unavailable")
    app.run(host=host, port=port, debug=True)
