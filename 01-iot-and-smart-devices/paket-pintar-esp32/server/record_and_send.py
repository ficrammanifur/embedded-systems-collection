import socket
import sounddevice as sd
import numpy as np
from scipy.signal import resample

# ================= CONFIG =================
HOST = "192.168.1.22"
PORT = 3333

DURATION = 3.0
INPUT_RATE = 48000
TARGET_RATE = 16000
CHANNELS = 1
GAIN = 4.0        # 🔥 SAMA KENCANG DENGAN TEST TONE

# ================= RECORD =================
print("🎤 Recording...")
audio = sd.rec(
    int(DURATION * INPUT_RATE),
    samplerate=INPUT_RATE,
    channels=CHANNELS,
    dtype='int16'
)
sd.wait()

audio = audio.flatten()

# ================= RESAMPLE =================
samples_target = int(len(audio) * TARGET_RATE / INPUT_RATE)
audio = resample(audio, samples_target)

# ================= GAIN + CLIP =================
audio = audio.astype(np.float32)
audio *= GAIN
audio = np.clip(audio, -32768, 32767)
audio = audio.astype(np.int16)

print("🔧 Resampled:")
print(f"  Samples: {len(audio)}")
print(f"  Duration: {len(audio)/TARGET_RATE:.1f} sec")
print(f"  Dtype: {audio.dtype}")
print("🔊 Max amplitude:", np.max(np.abs(audio)))

# ================= SEND =================
print("📤 Sending audio...")
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.connect((HOST, PORT))
sock.sendall(audio.tobytes())
sock.close()
print("✅ Done")
