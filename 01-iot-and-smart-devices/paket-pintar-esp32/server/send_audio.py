from flask import Flask, request, jsonify
import wave
import requests
import os

app = Flask(__name__)

UPLOAD_WAV = "input.wav"
ESP32_IP = "192.168.1.22"   # GANTI IP ESP32 KAMU
ESP32_PORT = 8080

@app.route("/upload_audio", methods=["POST"])
def upload_audio():
    raw_pcm = request.get_data()

    # Simpan jadi WAV (16kHz mono)
    with wave.open(UPLOAD_WAV, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(16000)
        wf.writeframes(raw_pcm)

    print(f"📥 Received {len(raw_pcm)} bytes")

    # Forward ke ESP32
    try:
        r = requests.post(
            f"http://{ESP32_IP}:{ESP32_PORT}/play",
            data=raw_pcm,
            timeout=5
        )
        print("📤 Sent to ESP32:", r.text)
    except Exception as e:
        print("ESP32 send error:", e)

    return jsonify({"status": "OK"}), 200


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000, debug=True)
