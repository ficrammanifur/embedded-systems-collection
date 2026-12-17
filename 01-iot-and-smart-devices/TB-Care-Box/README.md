# FINAL IMPLEMENTATION — TB CARE BOX

Bertindak sebagai Senior IoT Engineer, Firebase Developer, MQTT Engineer, dan Frontend Developer.

Bangun sistem TB Care Box sebagai smart medication adherence system berbasis ESP32, RFID, MQTT, Firebase, dan GitHub Pages.

## A. FINAL TECHNOLOGY STACK

Gunakan teknologi berikut:

- ESP32 DevKit V1: hardware controller.
- RFID RC522: patient identification.
- LCD I2C 16x2: display.
- Servo motor: electronic lock.
- Buzzer: audio notification.
- HiveMQ Cloud: MQTT broker.
- MQTT.js: browser MQTT client.
- Cloud Firestore: primary database.
- Firebase Authentication: user authentication.
- Firebase Security Rules: authorization.
- GitHub Pages: frontend hosting.
- HTML, CSS, JavaScript: frontend.

Jangan menggunakan Flask, Express.js, PHP, atau database server buatan sendiri.

Cloud Functions atau layanan serverless boleh digunakan hanya jika benar-benar diperlukan untuk operasi administratif atau integrasi yang tidak aman dilakukan dari browser.

## B. USER MANAGEMENT AND ROLE SYSTEM

Sistem mempunyai dua role:

1. ADMIN
2. HEALTHCARE_STAFF

### ADMIN PERMISSIONS

Admin memiliki akses penuh:

- Dashboard overview.
- Create patient.
- Edit patient.
- Delete atau deactivate patient.
- Register RFID UID.
- View all patients.
- Create schedules.
- Edit schedules.
- Delete schedules.
- View access logs.
- View therapy records.
- Monitor ESP32.
- Manage healthcare staff accounts.
- Configure device.

### HEALTHCARE STAFF PERMISSIONS

Healthcare Staff dapat:

- Login dashboard.
- Melihat data pasien.
- Melihat jadwal pasien.
- Membuat jadwal terapi.
- Mengedit jadwal terapi.
- Melihat access logs.
- Melihat therapy records.
- Monitoring perangkat.

Healthcare Staff tidak boleh:

- Membuat pasien.
- Menghapus pasien.
- Mengubah RFID UID.
- Mengelola akun Admin.
- Mengubah role pengguna.

### PATIENT REGISTRATION

Pasien tidak membuat akun login.

Admin mendaftarkan pasien melalui halaman Patient Management.

Buat form dengan:

- Patient ID.
- Patient Name.
- RFID UID.
- Date of Birth (opsional, jika diperlukan).
- Registration Date.
- Status Active/Inactive.
- Notes.

Sediakan tombol:

- Add Patient.
- Edit Patient.
- Register RFID.
- Deactivate Patient.
- Search Patient.

RFID UID harus unik.

Tambahkan fitur Register RFID yang menunggu kartu ditempelkan dan menerima UID melalui MQTT dari ESP32.

Admin harus dapat mengonfirmasi UID sebelum menyimpan pasien.

Jangan menganggap event RFID yang belum dikonfirmasi sebagai registrasi otomatis.

## C. FIREBASE DATABASE

Gunakan Cloud Firestore.

Collections:

users/{uid}
patients/{patientId}
schedules/{scheduleId}
access_logs/{eventId}
therapy_records/{recordId}
devices/{deviceId}

### users

Fields:
- uid
- name
- email
- role
- is_active
- created_at

Role hanya admin atau healthcare_staff.

Pengguna tidak boleh menaikkan role dirinya sendiri.

### patients

Fields:
- patient_id
- name
- rfid_uid
- is_active
- created_at
- updated_at

### schedules

Fields:
- schedule_id
- patient_id
- medication_time
- early_minutes
- late_minutes
- repeat_daily
- is_active
- created_at
- updated_at

### access_logs

Fields:
- event_id
- device_id
- patient_id
- patient_name
- rfid_uid
- schedule_id
- status
- reason
- timestamp

### devices

Fields:
- device_id
- online
- last_seen
- wifi_rssi
- servo_state
- firmware_version

Gunakan serverTimestamp() untuk timestamp yang ditulis oleh dashboard.

Gunakan timestamp yang berasal dari perangkat untuk mencatat waktu kejadian, tetapi jangan mempercayainya sebagai sumber waktu otoritatif tanpa validasi.

## D. FIREBASE SECURITY

Buat firestore.rules dengan role-based authorization.

Pastikan:

- Hanya authenticated users dapat mengakses dashboard data.
- Admin dapat create, update, dan deactivate patients.
- Healthcare Staff hanya dapat read patients.
- Admin dan Healthcare Staff dapat mengelola schedules sesuai kebijakan.
- Hanya role yang berwenang dapat membaca logs.
- Pengguna tidak bisa mengubah role sendiri.
- Pengguna tidak bisa membuat dirinya menjadi admin.
- Field dan tipe data divalidasi.

Bootstrap Admin pertama harus dilakukan melalui Firebase Console atau mekanisme administratif terpercaya.

Jangan menaruh Firebase Admin SDK atau service account key dalam frontend.

Jika pembuatan akun staf membutuhkan Admin SDK, implementasikan melalui Cloud Function yang memverifikasi bahwa pemanggil adalah Admin. Jangan menggunakan createUserWithEmailAndPassword dari sesi Admin untuk membuat staf karena tindakan tersebut dapat mengganti sesi pengguna yang sedang login.

## E. HIVEMQ CLOUD MQTT

Hubungkan ESP32 dan dashboard menggunakan HiveMQ Cloud.

Dashboard menggunakan MQTT.js melalui WebSocket TLS.

Konfigurasi:
- Broker hostname.
- MQTT TLS port.
- WebSocket TLS port.
- Username.
- Password.
- Client ID.

Gunakan port WebSocket TLS sesuai detail cluster HiveMQ Cloud, umumnya 8884.

Jangan hardcode credential MQTT di repository publik.

Buat topic:

tbcare/device/status
tbcare/device/heartbeat
tbcare/device/config
tbcare/device/command

tbcare/rfid/scan
tbcare/rfid/result

tbcare/patients/sync
tbcare/patients/update

tbcare/schedules/sync
tbcare/schedules/update

tbcare/logs/access
tbcare/logs/denied

Gunakan JSON payload dan event_id unik.

Gunakan retained message untuk konfigurasi terbaru yang diperlukan perangkat.

Jangan menganggap retained MQTT sebagai database historis.

Konfigurasikan ACL agar perangkat hanya dapat mengakses topic yang diperlukan dan dashboard memiliki akses sesuai kebutuhannya.

## F. DATA SYNCHRONIZATION

Ketika Admin membuat pasien:

1. Dashboard menyimpan pasien ke Firestore.
2. Dashboard mengirim pembaruan konfigurasi melalui MQTT.
3. ESP32 menerima konfigurasi.
4. ESP32 menyimpan data penting ke Preferences/NVS.
5. ESP32 mengirim status sinkronisasi.
6. Dashboard memperbarui status perangkat.

Ketika Admin mengubah jadwal:

1. Data diperbarui di Firestore.
2. Dashboard mengirim jadwal terbaru melalui MQTT.
3. ESP32 memperbarui konfigurasi lokal.
4. ESP32 mengirim acknowledgment.

Ketika pasien melakukan scan RFID:

1. ESP32 membaca UID.
2. ESP32 mencari pasien di konfigurasi lokal.
3. ESP32 memeriksa status pasien.
4. ESP32 memeriksa jadwal dan waktu.
5. ESP32 memeriksa apakah jadwal sudah diakses.
6. ESP32 mengirim hasil scan melalui MQTT.
7. Jika valid, servo membuka selama 5 detik.
8. ESP32 mengirim hasil akses.
9. Event harus dicatat ke Firestore secara persisten.

Jangan hanya mengandalkan browser yang sedang terbuka untuk menyimpan event penting. Browser dapat tertutup atau terputus dari HiveMQ.

Untuk pencatatan yang andal, buat integrasi event MQTT ke Firestore melalui layanan serverless atau mekanisme integrasi terpercaya yang tersedia. Jika belum diimplementasikan, jelaskan bahwa pencatatan event hanya dijamin ketika dashboard aktif dan tersambung.

## G. DASHBOARD UI

Buat desain dashboard medical IoT yang profesional.

Halaman:

1. Login
2. Overview
3. Patient Management
4. Schedule Management
5. Access Logs
6. Therapy Records
7. Device Monitoring
8. Staff Management
9. Settings

Overview menampilkan:
- Total patients.
- Active patients.
- Successful accesses.
- Denied accesses.
- Missed schedules.
- Device online/offline.
- MQTT connection.
- Recent activity.
- Therapy adherence chart.

Patient Management harus memiliki CRUD sesuai hak akses role.

Tambahkan modal untuk Add Patient dan Edit Patient.

Schedule Management harus dapat mengelola jadwal harian dan toleransi waktu.

Device Monitoring menampilkan heartbeat, RSSI, servo state, dan sinkronisasi.

Gunakan Firestore onSnapshot untuk data real-time.

## H. DEVICE AND ACCESS SAFETY

Gunakan:
- NTP Asia/Jakarta.
- RFID RC522.
- Servo GPIO13.
- Buzzer GPIO25.
- LCD I2C GPIO21/GPIO22.
- RC522 SS GPIO5, SCK18, MOSI23, MISO19, RST27.

Default schedule tolerance:
- 15 menit sebelum jadwal.
- 60 menit setelah jadwal.

Servo:
- Locked: 0°.
- Unlocked: 90°.
- Open duration: 5 seconds.

Satu jadwal hanya boleh menghasilkan satu akses berhasil per pasien per tanggal.

Jika konfigurasi tidak tersedia, kedaluwarsa, atau validitas waktu tidak dapat dipastikan, jangan membuka kotak.

Catat akses berhasil dan ditolak.

ACCESS_GRANTED tidak membuktikan pasien benar-benar menelan obat.

## I. PROJECT STRUCTURE

TB-Care-Box/
├── firmware/
│   ├── TB_Care_Box.ino
│   ├── config.h
│   └── README.md
├── dashboard/
│   ├── index.html
│   ├── dashboard.html
│   ├── css/style.css
│   ├── js/firebase.js
│   ├── js/mqtt.js
│   ├── js/auth.js
│   ├── js/patients.js
│   ├── js/schedules.js
│   ├── js/logs.js
│   └── js/app.js
├── firebase/
│   └── firestore.rules
└── README.md

## J. DELIVERY REQUIREMENTS

Jangan hanya membuat desain statis.

Implementasikan:

- ESP32 firmware.
- MQTT connection.
- RFID registration.
- Patient management.
- Role-based dashboard.
- Firebase Authentication.
- Cloud Firestore.
- Firestore Security Rules.
- Schedule management.
- Access validation.
- Device monitoring.
- MQTT synchronization.
- Event persistence strategy.
- GitHub Pages deployment.

Sediakan dokumentasi konfigurasi Firebase, HiveMQ Cloud, wiring, Arduino libraries, dan pengujian.

Lakukan audit keamanan dan konsistensi data sebelum menyelesaikan project.

Jangan mengarang bahwa fitur sudah bekerja jika belum diuji.
