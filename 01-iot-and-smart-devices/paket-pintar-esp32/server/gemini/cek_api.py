import os
from dotenv import load_dotenv
import google.generativeai as genai

load_dotenv()
genai.configure(api_key=os.getenv("GEMINI_API_KEY"))

# Ganti ke model yang ada di daftar Anda
# Saya sarankan 2.0 Flash karena sangat cepat dan handal
model = genai.GenerativeModel('gemini-2.0-flash') 

try:
    response = model.generate_content("Jawab singkat: Apakah koneksi API berhasil?")
    print("RESPON:", response.text)
except Exception as e:
    print("Masih error:", e)
