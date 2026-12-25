# 🌱 SMART FARM — ESP32 Automated Farming System

Sistem pertanian otomatis berbasis **ESP32 DevKit V1** dengan monitoring multi-sensor, kontrol relay via **Telegram Bot**, **Fuzzy Irrigation (Mamdani + Centroid)**, mode **offline fallback**, **power management**, dan **sistem daya hybrid baterai 3S1P + USB-C**.

---

## 📋 Daftar Isi

- [Fitur Utama](#-fitur-utama)
- [Arsitektur Sistem](#-arsitektur-sistem)
- [Power System Architecture](#-power-system-architecture)
- [Power Distribution](#-power-distribution)
- [Battery Charging System](#-battery-charging-system)
- [5V Power Distribution](#-5v-power-distribution)
- [Fan Power Configuration](#-fan-power-configuration)
- [Sensor & I2C Voltage Protection](#-sensor--i2c-voltage-protection)
- [Common Ground Configuration](#-common-ground-configuration)
- [Electrical Safety Checklist](#-electrical-safety-checklist)
- [Hardware & Wiring](#-hardware--wiring)
- [Library yang Dibutuhkan](#-library-yang-dibutuhkan)
- [Cara Setup](#-cara-setup)
- [Cara Kerja Sistem](#-cara-kerja-sistem)
- [Fuzzy Irrigation](#-fuzzy-irrigation)
- [State Machine WiFi](#-state-machine-wifi)
- [Power Management](#-power-management)
- [Flowchart Kontrol](#-flowchart-kontrol)
- [Daftar Perintah Telegram](#-daftar-perintah-telegram)
- [Kontrol via CMD (curl)](#-kontrol-via-cmd-curl)
- [Batasan Sistem](#-batasan-sistem)
- [Troubleshooting](#-troubleshooting)
- [Updated System Specifications](#-updated-system-specifications)

---

## Fitur Utama

| Fitur | Deskripsi |
|-------|-----------|
| Multi-Sensor | BH1750 (lux), Soil Moisture, Water Level, DHT22 (suhu + kelembaban) |
| Fuzzy Irrigation | Mamdani + Centroid, input Soil + Temp, output 0–100% |
| Auto Lighting | LED strip PWM menyesuaikan intensitas cahaya ruangan |
| LCD 16x2 I2C | Menampilkan status WiFi + status relay real-time |
| Telegram Bot | Monitoring + kontrol relay dari jarak jauh |
| Hybrid WiFi | Jalan terus tanpa internet, auto-AP saat offline |
| Power Management | Pompa tidak boleh barengan, Pompa > Fan, LED bebas |
| Hybrid Power | Baterai 3S1P + USB-C charging, auto-switch |
| Sensor On/Off | BH1750 bisa diaktifkan/nonaktifkan via Telegram |
| LCD Backlight Control | Otomatis via BH1750 atau manual via Telegram |
| Pump Timeout + Cooldown | Pompa auto-off 30 detik, cooldown 60 detik |
| Auto-Recovery | Reconnect WiFi otomatis tiap 60 detik |

---

## Arsitektur Sistem

### Diagram Blok Sistem

```mermaid
graph LR
    subgraph SENSORS["SENSORS"]
        BH1750["BH1750<br/>Lux<br/>I2C 0x23"]
        SOIL["Soil Moisture<br/>ADC 34"]
        WATER["Water Level<br/>ADC 35"]
        DHT["DHT22<br/>Temp + Humidity<br/>GPIO 4"]
    end

    subgraph ESP["ESP32 DevKit V1"]
        MCU["ESP32<br/>Main Controller"]
    end

    subgraph LCD["DISPLAY"]
        LCD16["LCD 16x2 I2C<br/>0x27"]
    end

    subgraph ACT["ACTUATORS"]
        LED["LED Strip<br/>PWM GPIO25"]
        R_LED["Relay LED<br/>GPIO 16"]
        R_P1["Relay Pump 1<br/>GPIO 27"]
        R_P2["Relay Pump 2<br/>GPIO 26"]
        R_FAN["Relay Fan<br/>GPIO 17"]
    end

    subgraph NET["NETWORK"]
        TG["Telegram Bot<br/>@Bergarden_bot"]
    end

    BH1750 -->|I2C 21/22| MCU
    SOIL -->|Analog| MCU
    WATER -->|Analog| MCU
    DHT -->|1-Wire| MCU
    MCU -->|I2C 21/22| LCD16
    MCU -->|PWM| LED
    MCU -->|Digital| R_LED
    MCU -->|Digital| R_P1
    MCU -->|Digital| R_P2
    MCU -->|Digital| R_FAN
    MCU <-->|WiFi| TG

    style MCU fill:#4a90e2,color:#fff
    style TG fill:#0088cc,color:#fff
    style LED fill:#f5a623,color:#fff
```

### Main Loop Alur Data

```mermaid
flowchart TD
    START([Loop Start]) --> WIFI[1. handleWiFi<br/>State Machine]
    WIFI --> LUX[2. Read BH1750<br/>jika sensor aktif]
    LUX --> SOIL[3. Read Soil<br/>ADC 34]
    SOIL --> WATER[4. Read Water<br/>ADC 35]
    WATER --> DHT[5. Read DHT22<br/>tiap 2 detik]
    DHT --> FUZZY[6. Update Fuzzy<br/>Mamdani + Centroid]
    FUZZY --> FADE[7. Brightness Fade<br/>smooth PWM]
    FADE --> LCD[8. Update LCD<br/>WiFi + relay]
    LCD --> BL[9. Backlight Check<br/>auto via BH1750]
    BL --> AUTO[10. autoControl<br/>relay logic + power lock]
    AUTO --> POLL[11. Telegram Poll<br/>jika ONLINE]
    POLL --> PUSH[12. Telegram Push<br/>tiap 30 detik]
    PUSH --> END([Loop End])

    style START fill:#2ecc71,color:#fff
    style END fill:#e74c3c,color:#fff
    style FUZZY fill:#9b59b6,color:#fff
```

---

## Power System Architecture

Sistem menggunakan baterai lithium-ion **3S1P (3 × 18650)** sebagai sumber daya utama. Tegangan baterai didistribusikan ke kipas DC melalui jalur baterai dan ke komponen elektronik melalui DC-DC step-down.

### Spesifikasi Power System

| Komponen | Spesifikasi | Fungsi |
|---|---|---|
| Battery Pack | 3S1P 18650 | Sumber daya utama |
| BMS | 3S 20A | Proteksi baterai |
| USB-C Module | 5V Input → 12V Boost | Sumber tegangan untuk rangkaian charging |
| Battery Charger | 12.6V CC/CV, 3S Li-ion | Pengisian baterai |
| DC-DC Step-Down | 9–12.6V → 5V | Distribusi daya elektronik |
| Main Switch | ON/OFF | Memutus distribusi daya utama |
| Capacitor | 100µF / 25V | Stabilisasi rail 5V |

### Battery Voltage Reference

| Kondisi | Tegangan Pack |
|---|---:|
| Fully Charged | 12.6V |
| Nominal | 11.1V |
| Tegangan Rendah | Bergantung pada spesifikasi sel dan batas proteksi BMS |

> **Important:** Baterai 3S menggunakan profil pengisian lithium-ion CC/CV dengan tegangan akhir 12.6V. Jangan menghubungkan output modul boost 12V secara langsung ke baterai atau terminal charging BMS tanpa rangkaian charger CC/CV yang sesuai.

---

## Power Distribution

### Diagram Distribusi Daya

```mermaid
flowchart TD
    USB["USB-C 5V Input"]
    BOOST["DC-DC Boost 5V to 12V"]
    CHARGER["3S Li-ion Charger<br/>CC/CV 12.6V"]
    BMS["BMS 3S 20A"]
    BATTERY["Battery Pack 3S1P<br/>3 x 18650"]

    USB --> BOOST
    BOOST -->|"12V Input"| CHARGER
    CHARGER -->|"12.6V CC/CV"| BMS
    BMS <-->|"Cell Connections"| BATTERY

    BATTERY --> BMS
    BMS -->|"Protected Discharge Output"| SWITCH["Main ON/OFF Switch"]

    SWITCH --> FAN["DC Fan 12V<br/>via Relay"]
    SWITCH --> BUCK["DC-DC Step-Down<br/>5V Output"]

    BUCK --> CAP["100uF / 25V<br/>Parallel 5V-GND"]
    CAP --> RAIL["5V Power Distribution"]

    RAIL --> ESP["ESP32 DevKit V1"]
    RAIL --> RELAY["4-Channel Relay Module"]
    RAIL --> LED["5V LED Strip"]
    RAIL --> P1["5V Pump 1"]
    RAIL --> P2["5V Pump 2"]
    RAIL --> LCD["LCD 16x2"]

    ESP -->|"3.3V"| SENSOR["DHT22 / Soil / Water / BH1750"]

    style BATTERY fill:#e74c3c,color:#fff
    style BMS fill:#f39c12,color:#fff
    style BUCK fill:#3498db,color:#fff
    style RAIL fill:#1abc9c,color:#fff
```

**Catatan:**
- Diagram menunjukkan arsitektur fungsional, bukan pinout universal BMS.
- Sambungan BMS harus mengikuti label terminal dan datasheet modul yang digunakan.
- Main switch ditempatkan pada jalur keluaran baterai yang telah diproteksi BMS, sebelum distribusi ke beban.
- Jalur charging sebaiknya tetap terhubung sesuai desain charging BMS dan tidak diasumsikan terputus oleh main switch.

### Cara Membaca Diagram

| Jalur | Fungsi |
|-------|--------|
| USB-C → Boost → Charger → BMS → Baterai | Jalur pengisian baterai (charging) |
| Baterai → BMS → Switch → Distribusi | Jalur pemakaian (discharge) |
| Baterai 12V → Kipas DC | Kipas langsung dari baterai via relay |
| Baterai → Step-Down 5V → Rail 5V | ESP32, relay, pompa, LED strip |
| ESP32 → 3.3V → Sensor | DHT22, Soil, Water, BH1750 |

> **Catatan**: Kapasitor 100µF/25V dipasang **paralel** antara jalur 5V dan GND (bukan seri). Polaritas kapasitor elektrolit harus benar.

---

## Battery Charging System

### Charging Architecture

```mermaid
flowchart LR
    A["USB-C 5V"] --> B["Boost Converter"]
    B --> C["12V Input"]
    C --> D["3S CC/CV Charger"]
    D --> E["12.6V Output"]
    E --> F["BMS Charging Port"]
    F --> G["3S1P Battery"]
```

### Charging Requirements

1. Gunakan charger khusus baterai lithium-ion 3S.
2. Tegangan akhir charging harus 12.6V.
3. Charger harus memiliki pengaturan arus CC dan tegangan CV.
4. Pastikan modul boost mampu menyediakan tegangan dan arus input yang diperlukan charger.
5. Pastikan BMS mendukung konfigurasi charging dan arus yang digunakan.

> Modul boost biasa hanya menaikkan tegangan. Modul tersebut bukan pengganti charger CC/CV.

### BMS Connection

Pada umumnya, BMS 3S memiliki koneksi:

| Terminal | Fungsi |
|---|---|
| B- | Negatif sel pertama |
| B1 | Titik tengah sel pertama dan kedua |
| B2 | Titik tengah sel kedua dan ketiga |
| B+ | Positif sel ketiga |
| P- | Jalur negatif keluaran beban |
| P+ | Jalur positif keluaran beban, jika menggunakan common-port |
| C- | Jalur negatif charging, jika menggunakan separate-port |

**Perhatian:** Konfigurasi terminal berbeda antarprodusen. Jangan menggunakan tabel ini sebagai instruksi penyambungan tanpa memeriksa label dan datasheet BMS aktual. Beberapa modul menggunakan common-port, sedangkan lainnya menggunakan separate-port.

---

## 5V Power Distribution

### Rekomendasi Kapasitas Step-Down

Dokumentasi awal menggunakan step-down 5V 3A. Namun, estimasi beban sistem dapat melampaui kapasitas tersebut.

| Komponen | Estimasi Arus |
|---|---:|
| ESP32 DevKit V1 | ~500mA |
| Relay Module 4CH | ~280mA |
| LED Strip | Hingga ~2A |
| Pump 1 | ~200–500mA |
| Pump 2 | ~200–500mA |
| LCD 16x2 | Bergantung modul |

Estimasi tersebut merupakan perkiraan awal, bukan hasil pengukuran aktual. Arus startup pompa dan kebutuhan arus LED perlu diperhitungkan.

**Rekomendasi:**
- Evaluasi penggunaan step-down **5V 5A**.
- Pastikan converter memiliki pendinginan yang memadai.
- Ukur arus total ketika beban aktif.
- Hindari mengoperasikan seluruh beban apabila arus melampaui kemampuan converter.

### Capacitor Installation (5V Power Rail)

Kapasitor elektrolit **100µF / 25V** dipasang secara **paralel** pada output DC-DC Step-Down 5V untuk membantu meredam fluktuasi tegangan sesaat akibat perubahan beban.

#### Wiring Diagram

```text
       DC-DC STEP-DOWN 5V
       ┌─────────────────┐
       │                 │
       │  OUT+      OUT- │
       └───┬─────────┬───┘
           │         │
           │         └────────────────── GND RAIL
           │                                  │
           │         ┌──────────────┐         │
           ├─────────┤ (+)          │         │
           │         │  100uF / 25V │         │
           │         │ (-)          ├─────────┘
           │         └──────────────┘
           │
           └────────────────────────── +5V RAIL
                                             │
                    ┌────────────────────────┤
                    │           │           │
                  ESP32       RELAY       LED/PUMP
                   5V          5V           5V
```

#### Connection Table

| Capacitor Terminal | Connection |
|---|---|
| Positive (+) | DC-DC Step-Down OUT+ (5V) |
| Negative (-) | DC-DC Step-Down OUT- (GND) |

#### Installation Notes

1. Pasang kapasitor pada output step-down, secara paralel antara 5V dan GND.
2. Terminal positif kapasitor dihubungkan ke jalur 5V.
3. Terminal negatif kapasitor dihubungkan ke jalur GND.
4. Perhatikan tanda strip pada badan kapasitor elektrolit, yang umumnya menunjukkan terminal negatif (-).
5. Pastikan polaritas benar sebelum sistem dinyalakan.

**Function:**
- Membantu meredam perubahan tegangan sesaat.
- Membantu mengurangi gangguan tegangan ketika beban berubah.
- Menjadi kapasitor penyangga pada rail distribusi 5V.

> **Important:** Kapasitor bukan pengganti power supply dengan kapasitas arus yang memadai. Pastikan DC-DC Step-Down mampu menyuplai seluruh beban sistem. Jangan memasang kapasitor dengan polaritas terbalik.

### MOSFET IRFZ44N — LED PWM Driver

LED strip 5V dikendalikan menggunakan MOSFET **IRFZ44N** dengan teknik PWM dari ESP32 untuk mengatur tingkat kecerahan LED.

#### Wiring Diagram

```text
             5V POWER SUPPLY
                   |
              Relay LED
                   |
                   +---------------- LED STRIP (+)
                                          |
                                     LED STRIP
                                          |
                   +---------------- LED STRIP (-)
                   |
                   D
ESP32 GPIO25 ─220Ω─ G  IRFZ44N
                   S
                   |
                   |
              COMMON GND
```

#### IRFZ44N Pinout

Dengan sisi tulisan komponen menghadap ke arah kita dan kaki mengarah ke bawah:

| Pin | Nama | Koneksi |
|---|---|---|
| Pin 1 | Gate (G) | GPIO25 melalui resistor 220Ω |
| Pin 2 | Drain (D) | LED Strip (-) |
| Pin 3 | Source (S) | Common GND |

**Catatan:** Pinout tersebut berlaku untuk IRFZ44N kemasan TO-220 dengan orientasi seperti dijelaskan. Periksa datasheet komponen sebelum pemasangan.

#### Connection Table

| Komponen | Koneksi |
|---|---|
| ESP32 GPIO25 | Resistor 220Ω → Gate |
| IRFZ44N Drain | LED Strip (-) |
| IRFZ44N Source | Common GND |
| LED Strip (+) | Output 5V dari relay LED |
| Power Supply GND | Common GND |
| ESP32 GND | Common GND |

#### Cara Kerja

1. ESP32 mengirimkan sinyal PWM melalui GPIO25.
2. Resistor 220Ω dipasang seri antara GPIO25 dan Gate.
3. MOSFET mengatur jalur negatif LED strip melalui Drain dan Source.
4. Perubahan duty cycle PWM mengatur tingkat kecerahan LED.

**Important:**
- Pastikan seluruh ground memiliki referensi yang sama.
- Gunakan MOSFET dengan kemampuan arus yang sesuai dengan beban LED.
- IRFZ44N bukan MOSFET logic-level yang ideal untuk dikendalikan langsung pada Gate 3.3V. Untuk performa switching yang optimal, pertimbangkan MOSFET logic-level yang spesifikasinya menjamin RDS(on) pada tegangan Gate 2.5–3.3V, atau gunakan gate driver yang sesuai.
- Tambahkan resistor pull-down sekitar 10kΩ antara Gate dan Source agar LED tetap OFF ketika ESP32 belum aktif.

---

## Fan Power Configuration

Kipas menggunakan DC fan 12V dengan arus nominal 0.25A.

Konfigurasi awal menggunakan jalur baterai melalui BMS dan relay.

```mermaid
flowchart LR
    BAT["Battery 3S1P"]
    BMS["BMS Protection"]
    SW["Main Switch"]
    RELAY["Relay Fan"]
    FAN["DC Fan 12V"]

    BAT --> BMS
    BMS --> SW
    SW --> RELAY
    RELAY --> FAN
```

Tegangan baterai 3S berubah mengikuti kondisi pengisian dan pemakaian. Oleh karena itu, kipas dapat menerima tegangan sekitar **9–12.6V** sesuai kondisi baterai dan batas proteksi sistem.

**Rekomendasi:**
- Periksa rentang tegangan input kipas.
- Jika kipas membutuhkan tegangan stabil 12V, gunakan regulator DC-DC 12V yang sesuai.
- Pastikan kontak relay mampu menangani arus kerja dan arus awal kipas.

---

## Sensor & I2C Voltage Protection

ESP32 DevKit V1 menggunakan logika GPIO **3.3V**. GPIO ESP32 tidak boleh menerima sinyal 5V secara langsung.

### Sensor Power

| Komponen | Pin ESP32 | Supply |
|---|---|---|
| DHT22 DATA | GPIO 4 | 3.3V logic |
| Soil Moisture AO | GPIO 34 | Maksimum 3.3V |
| Water Level AO | GPIO 35 | Maksimum 3.3V |
| BH1750 SDA | GPIO 21 | I2C 3.3V |
| BH1750 SCL | GPIO 22 | I2C 3.3V |
| LCD SDA | GPIO 21 | I2C 3.3V logic |
| LCD SCL | GPIO 22 | I2C 3.3V logic |

### LCD I2C Protection

LCD I2C backpack sering menggunakan pull-up SDA dan SCL yang mengikuti tegangan VCC modul.

Jika LCD diberi supply 5V dan jalur I2C tertarik ke 5V, GPIO ESP32 berisiko mengalami kerusakan.

Gunakan salah satu konfigurasi berikut:

1. Gunakan **level shifter I2C bidirectional** antara ESP32 dan LCD.
2. Pastikan pull-up SDA/SCL LCD menggunakan 3.3V dan rangkaian kompatibel dengan level logika ESP32.

> Jangan menghubungkan sinyal I2C 5V langsung ke ESP32.

### Analog Sensor Protection

Pastikan output analog soil moisture dan water level tidak melebihi batas tegangan ADC ESP32.

Jika sensor diberi supply 5V, periksa tegangan maksimum output AO sebelum dihubungkan ke GPIO 34 dan GPIO 35. Gunakan pembagi tegangan atau rangkaian proteksi apabila diperlukan.

---

## Common Ground Configuration

Seluruh rangkaian kontrol harus memiliki referensi ground yang sesuai.

```mermaid
flowchart TD
    GND["Common GND"]
    GND --> ESP["ESP32 GND"]
    GND --> SENSOR["Sensor GND"]
    GND --> RELAY["Relay Module GND"]
    GND --> MOS["MOSFET GND"]
    GND --> BUCK["Step-Down GND"]
    GND --> LOAD["5V Load GND"]
```

Pastikan jalur ground memiliki ukuran kabel yang sesuai arus beban. Sebaiknya gunakan distribusi ground yang baik untuk mengurangi gangguan akibat arus pompa dan LED.

---

## Electrical Safety Checklist

- [ ] Charger memiliki profil CC/CV 12.6V khusus lithium-ion 3S.
- [ ] BMS sesuai dengan konfigurasi baterai 3S1P.
- [ ] Rating arus discharge sel 18650 mencukupi beban sistem.
- [ ] Terminal BMS sudah diidentifikasi berdasarkan datasheet.
- [ ] Main switch dipasang pada jalur keluaran baterai terproteksi.
- [ ] Step-down mampu memenuhi arus beban aktual.
- [ ] Kipas memiliki rentang tegangan input yang sesuai.
- [ ] Relay memiliki rating DC yang memadai untuk pompa dan kipas.
- [ ] GPIO ESP32 terlindungi dari sinyal 5V.
- [ ] Tegangan analog sensor tidak melebihi batas ADC.
- [ ] Polaritas kapasitor sudah benar.
- [ ] Seluruh koneksi power dan ground diperiksa sebelum sistem dinyalakan.

---

## Hardware & Wiring

### Daftar Komponen

| Komponen | Jumlah | Keterangan |
|----------|--------|------------|
| ESP32 DevKit V1 | 1 | Main controller |
| BH1750 (GY-302) | 1 | Sensor cahaya I2C (0x23) |
| Soil Moisture Sensor | 1 | Analog output |
| Water Level Sensor | 1 | Analog output |
| DHT22 | 1 | Suhu + kelembaban |
| LCD 16x2 I2C | 1 | Alamat 0x27 |
| Modul Relay 4-channel | 1 | Active LOW (default) |
| MOSFET Module | 1 | IRFZ44N untuk PWM LED strip |
| LED Strip | 1 | 5V |
| Pompa 1 + Pompa 2 | 2 | 5V, relay-controlled |
| Fan DC | 1 | 12V, relay-controlled |
| Baterai 3S1P | 1 | 3× 18650 |
| BMS 3S 20A | 1 | Proteksi baterai |
| Charger CC/CV 12.6V | 1 | Untuk charging baterai |
| USB-C Boost 5V→12V | 1 | Sumber input charging |
| Step-Down 12V→5V | 1 | Rail 5V (rekomendasi 5A) |
| Kapasitor 100µF/25V | 1 | Paralel di rail 5V |
| Switch ON/OFF | 1 | Main switch |

### Diagram Wiring Sensor & LCD

```mermaid
graph LR
    ESP["ESP32"]

    subgraph SENSORS["Sensors (3.3V)"]
        DHT["DHT22<br/>DATA"]
        SOIL["Soil<br/>AO"]
        WATER["Water<br/>AO"]
        BH1750["BH1750<br/>SDA/SCL"]
    end

    subgraph I2C["I2C Bus"]
        BUS_SDA["SDA<br/>GPIO 21"]
        BUS_SCL["SCL<br/>GPIO 22"]
    end

    subgraph LCD["Display (5V)"]
        LCD16["LCD 16x2<br/>I2C 0x27"]
    end

    DHT -->|GPIO 4| ESP
    SOIL -->|GPIO 34| ESP
    WATER -->|GPIO 35| ESP
    BH1750 --> BUS_SDA
    BH1750 --> BUS_SCL
    BUS_SDA --> ESP
    BUS_SCL --> ESP
    LCD16 --> BUS_SDA
    LCD16 --> BUS_SCL

    style ESP fill:#4a90e2,color:#fff
    style BH1750 fill:#f5a623,color:#fff
    style LCD16 fill:#27ae60,color:#fff
```

### Diagram Wiring Aktuator & Relay

```mermaid
graph LR
    ESP["ESP32"]

    subgraph RELAY["Relay 4-Channel"]
        R_LED["Relay LED<br/>IN1 GPIO 16"]
        R_P1["Relay Pump1<br/>IN2 GPIO 27"]
        R_P2["Relay Pump2<br/>IN3 GPIO 26"]
        R_FAN["Relay Fan<br/>IN4 GPIO 17"]
    end

    subgraph ACT["Actuators"]
        LED["LED Strip 5V<br/>via MOSFET"]
        P1["Pump 1 5V"]
        P2["Pump 2 5V"]
        FAN["Fan 12V"]
    end

    MOSFET["MOSFET IRFZ44N<br/>PWM GPIO 25"]

    ESP -->|GPIO 16| R_LED
    ESP -->|GPIO 27| R_P1
    ESP -->|GPIO 26| R_P2
    ESP -->|GPIO 17| R_FAN
    ESP -->|GPIO 25 PWM| MOSFET

    R_LED -->|5V supply| LED
    MOSFET -->|PWM| LED
    R_P1 -->|5V supply| P1
    R_P2 -->|5V supply| P2
    R_FAN -->|12V battery| FAN

    style ESP fill:#4a90e2,color:#fff
    style MOSFET fill:#e67e22,color:#fff
    style FAN fill:#3498db,color:#fff
```

### Tabel Wiring ESP32 — Sensor & LCD

| Komponen | ESP32 | Tegangan |
|----------|-------|----------|
| **DHT22 DATA** | GPIO 4 | 3.3V |
| **Soil Moisture AO** | GPIO 34 | 3.3V |
| **Water Level AO** | GPIO 35 | 3.3V |
| **BH1750 SDA** | GPIO 21 | 3.3V |
| **BH1750 SCL** | GPIO 22 | 3.3V |
| **LCD SDA** | GPIO 21 | 3.3V (via level shifter) |
| **LCD SCL** | GPIO 22 | 3.3V (via level shifter) |
| **LCD Address** | 0x27 | - |

### Tabel Wiring ESP32 — Aktuator

| Komponen | GPIO ESP32 | Jalur Positif | Jalur Negatif |
|----------|-----------|---------------|---------------|
| **MOSFET LED PWM** | GPIO 25 | 5V via relay ke LED+ | LED- → MOSFET → GND |
| **Relay LED Supply** | GPIO 16 | 5V | GND |
| **Relay Pump 1** | GPIO 27 | 5V via kontak relay | GND |
| **Relay Pump 2** | GPIO 26 | 5V via kontak relay | GND |
| **Relay Fan** | GPIO 17 | 12V baterai via kontak relay | GND baterai |

### Tabel Wiring Power

| Dari | Ke | Tegangan |
|------|-----|----------|
| USB-C | Boost 5V→12V | 5V |
| Boost | Charger CC/CV | 12V |
| Charger CC/CV | BMS charging port | 12.6V |
| Battery 3S1P | BMS B+/B-/B1/B2 | 3S |
| BMS P+/P- | Main switch | 9–12.6V |
| Main switch | Step-down | 9–12.6V |
| Main switch | Relay Fan → Fan 12V | Tegangan baterai |
| Step-down | Kapasitor + rail 5V | 5V |
| Rail 5V | ESP32 VIN | 5V |
| Rail 5V | Relay 4ch VCC | 5V |
| Rail 5V | LED strip via relay | 5V |
| Rail 5V | Pompa 1 + Pompa 2 via relay | 5V |
| ESP32 3.3V | DHT22, Soil, Water, BH1750 | 3.3V |

### Polaritas Relay

Default kode menggunakan **Active LOW**:

```cpp
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH
```

Jika modul relay Anda **Active HIGH**, tukar keduanya di kode.

---

## Library yang Dibutuhkan

Install via **Arduino IDE → Library Manager**:

| Library | Author | Fungsi |
|---------|--------|--------|
| **WiFiManager** | tzapu | konfigurasi jaringan (WiFi provisioning) |
| **UniversalTelegramBot** | Brian Lough | Telegram Bot |
| **ArduinoJson** | Benoit Blanchon | JSON parser |
| **BH1750** | Christopher Laws | Sensor cahaya |
| **LiquidCrystal I2C** | Frank de Brabander | LCD I2C |
| **DHT sensor library** | Adafruit | DHT22 |

> Tidak perlu library `Ping.h` — deteksi internet pakai DNS resolve (`WiFi.hostByName`).

### Board Setting

- **Board**: ESP32 Dev Module
- **Upload Speed**: 115200
- **Partition Scheme**: Default 4MB
- **Arduino Core**: ESP32 v3.x (untuk `ledcAttach`)

---

## Cara Setup

### 1. Upload Kode

Buka file `.ino` di Arduino IDE, pilih board **ESP32 Dev Module**, klik **Upload**.

### 2. Akses Poin (Pertama Kali)

1. ESP32 akan buat hotspot **`SmartFarm-AP`** password **`12345678`**
2. Connect HP/laptop ke hotspot tersebut
3. Buka browser → `http://192.168.4.1`
4. Pilih WiFi rumah, masukkan password, simpan
5. ESP32 restart dan connect ke WiFi

### 3. Aktivasi Telegram Bot

1. Buka Telegram → cari **@Bergarden_bot**
2. Kirim `/start` atau `/help`
3. Bot akan balas dengan daftar perintah
4. Status otomatis di-push tiap **30 detik**

### 4. Verifikasi LCD

| Tampilan | Arti |
|----------|------|
| `192.168.1.x` | WiFi ONLINE |
| `WiFi: NO INET` | WiFi OK, internet mati |
| `AP:SmartFarm-AP` | Mode AP (belum connect) |
| `WiFi Connecting` | Sedang connect |

---

## Cara Kerja Sistem

### A. Pembacaan Sensor

| Sensor | Interval | Metode |
|--------|----------|--------|
| BH1750 (lux) | 500 ms | I2C, continuous high-res |
| Soil Moisture | Setiap loop | ADC 12-bit |
| Water Level | Setiap loop | ADC 12-bit, rata-rata 20 sampel |
| DHT22 | 2000 ms | 1-wire |

### B. Mapping Lux → Brightness LED

| Lux | Brightness | Kondisi |
|-----|-----------|---------|
| ≤ 50 | 100% (255) | Gelap total |
| 51–100 | 100% → 90% | Redup |
| 101–200 | 90% → 75% | Redup sedang |
| 201–300 | 75% → 60% | Normal |
| 301–500 | 60% → 40% | Terang |
| 501–750 | 40% → 20% | Sangat terang |
| 751–1000 | 20% → 0% | Sangat terang |
| > 1000 | 0% | Siang hari |

Transisi menggunakan **fade halus** (step 5 per 30 ms) agar tidak "jeglek".

### C. Threshold Sensor

| Sensor | Threshold | Status |
|--------|-----------|--------|
| Soil (kering) | ≥ 2.30 V | `KERING` |
| Soil (basah) | ≤ 1.60 V | `BASAH` |
| Soil (normal) | 1.60–2.30 V | `NORMAL` |
| Water (kosong) | ≤ 0.1% | `KOSONG` |
| Water (rendah) | ≤ 20% | `RENDAH` |
| Water (penuh) | ≥ 80% | `PENUH` |
| Suhu (panas) | > 30°C | Fan ON |

### D. Logika Auto Control

```mermaid
flowchart TD
    AUTO([autoMode = true]) --> FUZZY[Fuzzy Irrigation<br/>Soil + Temp → Demand]

    FUZZY --> P1{Demand >= 40%?}
    P1 -->|Ya| W1[Pump1 WANTED = ON]
    P1 -->|Tidak| N1[Pump1 WANTED = OFF]

    AUTO --> P2{Water RENDAH?}
    P2 -->|Ya| W2[Pump2 WANTED = ON]
    P2 -->|Tidak| N2[Pump2 WANTED = OFF]

    AUTO --> F{Fan suhu > 30C?}
    F -->|Ya| WF[Fan WANTED = ON]
    F -->|Tidak| NF[Fan WANTED = OFF]

    W1 --> LOCK
    N1 --> LOCK
    W2 --> LOCK
    N2 --> LOCK
    WF --> LOCK
    NF --> LOCK

    LOCK[POWER LOCK<br/>- P1 & P2 tidak barengan<br/>- Pompa ON → Fan OFF<br/>- Cooldown 60s after timeout<br/>- LED bebas]

    LOCK --> APPLY[Apply ke relay]

    style LOCK fill:#e74c3c,color:#fff
    style APPLY fill:#2ecc71,color:#fff
    style FUZZY fill:#9b59b6,color:#fff
```

### E. Logika Manual Control

```mermaid
flowchart TD
    MAN([autoMode = false]) --> CMD[User kirim perintah<br/>Telegram: /fan_on, /pump1_on, dll]
    CMD --> FLAG[Set manual override flag]
    FLAG --> LOCK[POWER LOCK tetap berlaku]
    LOCK --> APPLY[Apply ke relay]
    APPLY --> WAIT[Menunggu perintah berikut]
    WAIT --> RESET{User kirim /auto?}
    RESET -->|Ya| AUTO[Kembali ke AUTO]
    RESET -->|Tidak| WAIT

    style LOCK fill:#e74c3c,color:#fff
    style AUTO fill:#2ecc71,color:#fff
```

---

## Fuzzy Irrigation

Sistem irigasi menggunakan **Fuzzy Mamdani** dengan defuzzifikasi **Centroid** untuk menentukan kebutuhan irigasi (0–100%). Fuzzy hanya menentukan *seberapa besar kebutuhan penyiraman*; durasi dan pengaman pompa tetap diatur oleh sistem.

### Metode

| Komponen | Metode |
|---|---|
| Inference | Mamdani |
| AND operator | Minimum |
| Aggregation | Maximum |
| Defuzzification | Centroid (numerik 0–100) |
| Output step | 1.0 |

### Membership Function — Input

**Soil Moisture (%)**

| Membership | Rentang | Tipe |
|---|---|---|
| Dry | 0–40% | Trapesium (0, 0, 25, 40) |
| Normal | 25–75% | Segitiga (25, 50, 75) |
| Wet | 60–100% | Trapesium (60, 80, 100, 100) |

**Temperature (°C)**

| Membership | Rentang | Tipe |
|---|---|---|
| Cold | 0–24°C | Trapesium (0, 0, 18, 24) |
| Normal | 20–34°C | Segitiga (20, 27, 34) |
| Hot | 30–45°C | Trapesium (30, 35, 45, 45) |

### Membership Function — Output

**Irrigation Demand (%)**

| Membership | Nilai Representatif | Tipe |
|---|---|---|
| OFF | 0 | Trapesium (0, 0, 5, 15) |
| LOW | 25 | Segitiga (10, 25, 40) |
| MEDIUM | 50 | Segitiga (35, 50, 65) |
| HIGH | 75 | Segitiga (60, 75, 90) |
| VERY HIGH | 100 | Trapesium (85, 95, 100, 100) |

### Fuzzy Rule Base (9 Aturan)

| Soil \ Temp | Cold | Normal | Hot |
|---|---|---|---|
| **Dry** | MEDIUM | HIGH | VERY HIGH |
| **Normal** | OFF | LOW | MEDIUM |
| **Wet** | OFF | OFF | OFF |

Intinya: kelembapan tanah menjadi faktor utama. Suhu meningkatkan kebutuhan irigasi ketika tanah mulai kering, tetapi tanah yang sudah basah tidak memicu penyiraman.

### Threshold & Cooldown

| Parameter | Nilai | Keterangan |
|---|---|---|
| `IRRIGATION_START_THRESHOLD` | 40% | Pump 1 aktif jika demand ≥ 40% |
| `PUMP_TIMEOUT` | 30 detik | Pump 1 auto-off setelah 30s aktif |
| `PUMP_COOLDOWN` | 60 detik | Pump 1 tidak bisa aktif lagi setelah timeout |

**Penting:** Cooldown mencegah pompa langsung menyala lagi ketika tanah masih kering setelah satu siklus penyiraman selesai.

### Fuzzy Flowchart

```mermaid
flowchart TD
    START([Loop]) --> READ[Read Soil + Temp]
    READ --> FUZZ[Fuzzification<br/>Soil: Dry/Normal/Wet<br/>Temp: Cold/Normal/Hot]
    FUZZ --> RULE[Rule Evaluation<br/>9 rules, AND = min]
    RULE --> AGG[Aggregation<br/>MAX across rules]
    AGG --> DEFUZZ[Defuzzification<br/>Centroid 0-100]
    DEFUZZ --> DEMAND[Irrigation Demand %]

    DEMAND --> THRESH{Demand >= 40%?}
    THRESH -->|Ya| ACTIVE[Pump1 WANTED = ON]
    THRESH -->|Tidak| INACTIVE[Pump1 WANTED = OFF]

    ACTIVE --> COOL{Cooldown active?}
    COOL -->|Ya| WAIT[Wait cooldown]
    COOL -->|Tidak| TIMEOUT{Timeout 30s?}
    TIMEOUT -->|Ya| OFF[Pump1 OFF + start cooldown]
    TIMEOUT -->|Tidak| ON[Pump1 ON]

    INACTIVE --> OFF2[Pump1 OFF]
    WAIT --> OFF2

    style FUZZ fill:#9b59b6,color:#fff
    style DEFUZZ fill:#9b59b6,color:#fff
    style ON fill:#2ecc71,color:#fff
    style OFF fill:#e74c3c,color:#fff
```

### Test Skenario Fuzzy

| Soil | Temp | Expected Demand | Expected Pump |
|---|---|---|---|
| 15% | 22°C | ~50% (MEDIUM) | ON |
| 15% | 35°C | ~70% (HIGH) | ON |
| 45% | 27°C | ~30% (LOW) | OFF |
| 45% | 35°C | ~40% (MEDIUM) | ON |
| 85% | 35°C | ~0% (OFF) | OFF |

> Nilai aktual adalah hasil centroid, mungkin tidak persis sama dengan tabel. Yang penting **urutan relatif** benar.

### Serial Monitor Output

Setiap 2 detik akan print:

```
========== FUZZY IRRIGATION ==========
Soil Moisture     : 25.5 %
Temperature       : 31.2 C
Irrigation Demand : 65.3 %
Pump 1 Decision   : IRRIGATION REQUIRED
======================================
```

### Perintah Telegram Fuzzy

| Perintah | Fungsi |
|---|---|
| `/fuzzy` | Lihat hasil fuzzy: demand, threshold, cooldown |

---

## State Machine WiFi

```mermaid
stateDiagram-v2
    [*] --> BOOT
    BOOT --> CONNECTING: WiFiManager.autoConnect()
    BOOT --> AP_MODE: timeout/gagal

    CONNECTING --> ONLINE: hasInternet() = true
    CONNECTING --> NO_INTERNET: hasInternet() = false

    ONLINE --> NO_INTERNET: internet lost
    ONLINE --> AP_MODE: router lost

    NO_INTERNET --> ONLINE: internet kembali
    NO_INTERNET --> AP_MODE: >30s tanpa internet

    AP_MODE --> CONNECTING: retry tiap 60s
    AP_MODE --> AP_MODE: masih gagal

    state ONLINE {
        [*] --> TELEGRAM_ACTIVE
        TELEGRAM_ACTIVE: Telegram polling aktif<br/>Push status tiap 30s
        TELEGRAM_ACTIVE: Sensor + relay jalan
    }

    state NO_INTERNET {
        [*] --> TELEGRAM_OFF
        TELEGRAM_OFF: Telegram OFF<br/>Sensor + relay tetap jalan
    }

    state AP_MODE {
        [*] --> AP_HOTSPOT
        AP_HOTSPOT: SSID SmartFarm-AP<br/>Password 12345678<br/>Sensor + relay jalan
    }
```

### Perilaku Tiap State

| State | LCD Baris 1 | Telegram | Sensor + Relay | Retry |
|-------|-------------|----------|----------------|-------|
| `ONLINE` | IP address | Aktif | Jalan | - |
| `NO_INTERNET` | `WiFi: NO INET` | OFF | Jalan | Cek tiap 10s |
| `AP_MODE` | `AP:SmartFarm-AP` | OFF | Jalan | Coba router tiap 60s |
| `CONNECTING` | `WiFi Connecting` | OFF | Jalan | - |

**Kunci**: Apapun state WiFi, **logic sensor & relay tetap jalan**. Telegram hanya untuk monitoring/kontrol manual saat online.

---

## Power Management

Aturan power lock untuk mencegah beban listrik berlebih:

| Kondisi | Pump 1 | Pump 2 | Fan | LED Strip |
|---------|--------|--------|-----|-----------|
| Normal | OFF | OFF | Bebas | Bebas |
| Pump 1 ON | **ON** | **OFF** | **OFF** | Bebas |
| Pump 2 ON | **OFF** | **ON** | **OFF** | Bebas |
| Fan ON | Bebas | Bebas | ON | Bebas |

### Diagram Power Lock

```mermaid
flowchart TD
    WANT[Permintaan relay dari auto/manual] --> CHECK{Pump1 & Pump2<br/>ingin ON barengan?}

    CHECK -->|Ya| PRIO[Prioritaskan yang<br/>lebih lama running<br/>Paksa lainnya OFF]
    CHECK -->|Tidak| NEXT

    PRIO --> NEXT{Pompa aktif?}

    NEXT -->|Ya| FANOFF[Fan dipaksa OFF<br/>fanForceOff = true]
    NEXT -->|Tidak| DONE

    FANOFF --> DONE[Apply semua relay]

    style PRIO fill:#f39c12,color:#fff
    style FANOFF fill:#e74c3c,color:#fff
    style DONE fill:#2ecc71,color:#fff
```

### Penjelasan

- Pompa 1 + Pompa 2 tidak boleh barengan — yang lebih lama running diprioritaskan
- Pompa (1 atau 2) + Fan tidak boleh barengan — pompa diprioritaskan, fan dipaksa OFF
- LED Strip selalu bebas — boleh ON barengan dengan apapun
- Tanda `LOCKED` di Telegram menunjukkan relay yang dipaksa OFF

---

## Flowchart Kontrol

### Flowchart Utama (Sistem Kontrol)

```mermaid
flowchart TD
    START([Mulai]) --> INIT[Inisialisasi ESP32<br/>WiFi + Sensor + LCD]
    INIT --> LOOP[Loop Utama]

    LOOP --> READ[Baca Sensor<br/>Soil, Water, DHT, BH1750]
    READ --> CALC[Hitung nilai<br/>Soil %, Water %, lux]
    CALC --> FUZZY[Update Fuzzy<br/>Mamdani + Centroid]
    FUZZY --> MODE{autoMode?}

    MODE -->|AUTO| EVAL[Evaluasi threshold<br/>+ fuzzy demand]
    MODE -->|MANUAL| OVERRIDE[Manual override<br/>dari Telegram]

    EVAL --> LOCK[Power Lock<br/>Pompa/Fan]
    OVERRIDE --> LOCK

    LOCK --> ACTUATE[Aktuasi Relay<br/>+ PWM LED]

    ACTUATE --> DISPLAY[Update LCD<br/>+ Fade LED]
    DISPLAY --> COMM{Telegram?}

    COMM -->|Ada pesan| PROC[Proses perintah]
    COMM -->|Tidak ada| NEXT

    PROC --> NEXT{Cek interval<br/>berikutnya}
    NEXT -->|Loop| LOOP
    NEXT -->|Push status| PUSH[Push status<br/>tiap 30s]
    PUSH --> LOOP

    style START fill:#2ecc71,color:#fff
    style LOCK fill:#e74c3c,color:#fff
    style ACTUATE fill:#3498db,color:#fff
    style FUZZY fill:#9b59b6,color:#fff
```

### Flowchart Pengendalian LED Otomatis

```mermaid
flowchart TD
    START([Loop]) --> READ{BH1750<br/>sensor aktif?}

    READ -->|Ya| MEASURE[Baca BH1750<br/>Ukur lux]
    READ -->|Tidak| SKIP[Skip<br/>LED manual]

    MEASURE --> CALC[Hitung target<br/>brightness 0-255]

    CALC --> MAP{Lux range?}
    MAP -->|≤ 50| B100[Set 100% = 255]
    MAP -->|51-100| B90[Set 90% = 230]
    MAP -->|101-200| B75[Set 75% = 191]
    MAP -->|201-300| B60[Set 60% = 153]
    MAP -->|301-500| B40[Set 40% = 102]
    MAP -->|501-750| B20[Set 20% = 51]
    MAP -->|751-1000| B0[Set 0-20%]
    MAP -->|> 1000| B00[Set 0%]

    B100 --> FADE
    B90 --> FADE
    B75 --> FADE
    B60 --> FADE
    B40 --> FADE
    B20 --> FADE
    B0 --> FADE
    B00 --> FADE

    FADE[Fade PWM<br/>step 5 per 30ms] --> GPIO[GPIO 25<br/>MOSFET]
    GPIO --> LED[LED Strip<br/>brightness update]

    SKIP --> END([Loop End])
    LED --> END

    style GPIO fill:#e67e22,color:#fff
    style LED fill:#f5a623,color:#fff
```

### Flowchart Pengisian & Proteksi Baterai

```mermaid
flowchart LR
    USBC["USB-C<br/>5V Input"] --> CHARGER["Charger<br/>CC/CV 12.6V"]
    CHARGER -->|Charge| BMS["BMS 3S 20A<br/>+ Charge protection"]
    BMS -->|B+/B-| BATT["Baterai 3S1P<br/>3 x 18650"]
    BATT -->|Discharge| BMS
    BMS -->|P+/P-| SW["Switch"]
    SW --> LOAD["Load<br/>Fan 12V + Step-down"]

    style USBC fill:#3498db,color:#fff
    style CHARGER fill:#f39c12,color:#fff
    style BMS fill:#e74c3c,color:#fff
    style BATT fill:#2ecc71,color:#fff
```

---

## Daftar Perintah Telegram

### Perintah Status

| Perintah | Fungsi |
|----------|--------|
| `/status` | Lihat semua data sensor + status relay + fuzzy |
| `/debug` | Debug lengkap (WiFi, sensor, flag manual, fuzzy) |
| `/fuzzy` | Lihat hasil fuzzy: demand, threshold, cooldown |
| `/gpio` | Level GPIO relay saat ini |
| `/sensor_status` | Status BH1750 (hardware + enabled) |
| `/help` | Bantuan |

### Kontrol Mode

| Perintah | Fungsi |
|----------|--------|
| `/auto` | Mode AUTO (reset semua manual override) |

### Kontrol Relay (Manual)

| Perintah | Fungsi | Efek Power Lock |
|----------|--------|-----------------|
| `/fan_on` | Fan ON | Jika pompa ON, fan dipaksa OFF; manual menang → pompa OFF |
| `/fan_off` | Fan OFF | - |
| `/pump1_on` | Pump1 ON | Pump2 + Fan dipaksa OFF |
| `/pump1_off` | Pump1 OFF | - |
| `/pump2_on` | Pump2 ON | Pump1 + Fan dipaksa OFF |
| `/pump2_off` | Pump2 OFF | - |

### Kontrol LED Strip

| Perintah | Fungsi |
|----------|--------|
| `/led_on` | LED 100% |
| `/led_off` | LED 0% |
| `/led_set <0-100>` | LED brightness custom |
| `/led_auto` | LED auto via BH1750 |

### Kontrol Backlight LCD

| Perintah | Fungsi |
|----------|--------|
| `/lcd_on` | Backlight ON (manual) |
| `/lcd_off` | Backlight OFF (manual) |
| `/lcd_auto` | Backlight auto via BH1750 |

### Kontrol Sensor BH1750

| Perintah | Fungsi |
|----------|--------|
| `/sensor_on` | Aktifkan BH1750 |
| `/sensor_off` | Nonaktifkan BH1750 |
| `/sensor_status` | Cek status sensor |

### Debug

| Perintah | Fungsi |
|----------|--------|
| `/relaytest` | Tes semua relay ON 2 detik lalu OFF |

---

## Kontrol via CMD (curl)

### Format Dasar

```cmd
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/PERINTAH"
```

### Contoh

```cmd
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/status"
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/fan_on"
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/pump1_on"
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/fuzzy"
curl -s -X POST "https://api.telegram.org/bot9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA/sendMessage" -d "chat_id=6915327822&text=/led_set%2050"
```

### File `.bat` (Paling Praktis)

Buat file **`farm.bat`** di Desktop:

```bat
@echo off
set TOKEN=9056996576:AAF29c5psSq-pXx8NhOkMThEhkjXvBvg7aA
set CHAT=6915327822

if "%1"=="" (
    echo Usage: farm.bat ^<command^>
    echo Contoh: farm.bat status ^| farm.bat fan_on ^| farm.bat pump1_on
    exit /b
)

set CMD=%*
set CMD=%CMD: =%%20%

curl -s -X POST "https://api.telegram.org/bot%TOKEN%/sendMessage" -d "chat_id=%CHAT%&text=/%CMD%"
echo.
```

**Cara pakai**:

```cmd
farm.bat status
farm.bat fan_on
farm.bat pump1_on
farm.bat fuzzy
farm.bat led_set 50
farm.bat sensor_off
farm.bat relaytest
```

### Tips

- Lihat **balasan bot** di **aplikasi Telegram**, bukan di CMD
- Spasi di CMD harus **`%20`** untuk `/led_set 50` → `/led_set%2050`
- Cek bot online: `curl -s "https://api.telegram.org/botTOKEN/getMe"`
- Jangan pakai `"..."` sebagai singkatan — harus URL lengkap

---

## Batasan Sistem

### 1. Sensor & Aktuator

| Batasan | Nilai | Alasan |
|---------|-------|--------|
| Pompa barengan | Dilarang | Power management |
| Pompa + Fan barengan | Dilarang | Power management |
| Fan + LED | Boleh | Tidak dibatasi |
| Pompa + LED | Boleh | Tidak dibatasi |
| Pump timeout (auto) | 30 detik | Proteksi pompa kering |
| Pump cooldown | 60 detik | Cegah siklus terlalu cepat |
| Pump timeout (manual) | ∞ | User control penuh |
| Soil threshold kering | 2.30 V | Kalibrasi |
| Soil threshold basah | 1.60 V | Kalibrasi |
| Water threshold rendah | 20% | Kalibrasi |
| Water threshold penuh | 80% | Kalibrasi |
| Suhu fan ON | > 30°C | Threshold |

### 2. Fuzzy

| Batasan | Nilai |
|---------|-------|
| Method | Mamdani |
| AND operator | Minimum |
| Aggregation | Maximum |
| Defuzzification | Centroid (numerik 0–100) |
| Output step | 1.0 |
| Start threshold | 40% |
| Rule base | 9 rules (3×3) |
| Input Soil | Dry / Normal / Wet |
| Input Temp | Cold / Normal / Hot |
| Output | OFF / LOW / MEDIUM / HIGH / VERY HIGH |

### 3. WiFi & Network

| Batasan | Nilai |
|---------|-------|
| Cek internet | Tiap 10 detik (DNS resolve) |
| Timeout no-internet → AP | 30 detik |
| AP retry connect | Tiap 60 detik |
| AP hotspot SSID | `SmartFarm-AP` |
| AP password | `12345678` |
| WiFiManager portal timeout | 180 detik |

### 4. Telegram

| Batasan | Nilai |
|---------|-------|
| Polling interval | Tiap 2 detik |
| Push status otomatis | Tiap 30 detik |
| Chat ID diizinkan | Hanya `6915327822` |
| Bot token | Harus valid (jangan bocor) |
| Internet wajib | Ya (untuk Telegram) |

### 5. LCD & Backlight

| Batasan | Nilai |
|---------|-------|
| Backlight auto (BH1750) | Lux < 50 ON, > 200 OFF |
| Backlight PWM / redup | Tidak support (ON/OFF only) |
| LCD baris 2 | `P1:X P2:X F:X` |
| Backlight manual override | Tetap jalan meski BH1750 mati |

### 6. Sensor BH1750

| Batasan | Nilai |
|---------|-------|
| Alamat I2C | 0x23 (default) / 0x5C (ADDR=VCC) |
| Mode | Continuous high-res |
| Bisa dimatikan | Via `/sensor_off` |
| Fallback jika tidak ada | LED manual, backlight default ON |

### 7. Sistem Keseluruhan

| Batasan | Nilai |
|---------|-------|
| Jumlah LCD | 1 (I2C 0x27) |
| Client Telegram | 1 (hanya ALLOWED_CHAT_ID) |
| OTA update | Tidak support |
| Log ke SD card | Tidak support |
| Data logging | Hanya via Telegram push |
| Reset WiFi | Hapus kredensial via WiFiManager |

### 8. Hal yang Tidak Bisa Dilakukan

- Kontrol relay **tanpa internet** (kecuali auto mode tetap jalan)
- Lihat status **tanpa Telegram** saat offline (kecuali via Serial Monitor)
- Update OTA
- Simpan log ke SD card
- Kontrol backlight LCD secara PWM (hanya ON/OFF)
- Kontrol relay selain 4 channel
- Ganti threshold sensor via Telegram (harus edit kode)
- Ganti membership function fuzzy via Telegram (harus edit kode)

---

## Troubleshooting

### LCD menampilkan `BH1750 ERROR`

**Penyebab**: Sensor tidak terdeteksi saat boot.

**Solusi**:
1. Cek wiring SDA (21) dan SCL (22) tidak terbalik
2. Cek VCC sensor = 3.3V
3. Cek alamat I2C dengan I2C Scanner
4. Coba alamat 0x5C jika ADDR terhubung ke VCC
5. Atau abaikan, sistem tetap jalan tanpa BH1750

### Relay tidak "klik"

**Penyebab**: Polaritas relay salah atau VCC kurang.

**Solusi**:
1. Pastikan **VCC modul relay = 5V**
2. Cek polaritas — jika Active HIGH, tukar di kode:
   ```cpp
   #define RELAY_ON   HIGH
   #define RELAY_OFF  LOW
   ```
3. Tes via `/relaytest` di Telegram

### Pompa tidak mau ON meski sensor menunjukkan kering

**Cek**:
1. `/fuzzy` → lihat apakah demand ≥ 40%
2. `/status` → lihat `LOCKED`
3. `/gpio` → cek level GPIO
4. Pastikan `/auto` sudah dikirim (tidak manual mode)
5. Cek cooldown 60 detik (jika baru saja timeout)
6. Cek timeout 30 detik

### Telegram bot tidak membalas

**Cek**:
1. LCD menampilkan `ONLINE`?
2. Serial Monitor menunjukkan `Telegram cmd: /...`?
3. `ALLOWED_CHAT_ID` sesuai?
4. Bot token valid? (`curl getMe`)

### WiFi sering putus

**Solusi**:
1. Naikkan `WIFI_LOST_TIMEOUT` ke 60000
2. Pastikan router tidak memblokir ESP32
3. Kurangi jarak ESP32 ke router

### `ledcAttach` error saat compile

**Penyebab**: Arduino Core ESP32 v2.x belum punya `ledcAttach`.

**Solusi**: Update core ke v3.x, atau ganti kode:
```cpp
ledcSetup(0, PWM_FREQ, PWM_RESOLUTION);
ledcAttachPin(MOSFET_LED_PIN, 0);
ledcWrite(0, brightness);
```

### `Ping.h: No such file or directory`

**Solusi**: Kode final **sudah tidak pakai `Ping.h`** — deteksi internet pakai DNS resolve. Hapus `#include <Ping.h>` jika masih ada.

### Kipas 12V tidak mau nyala

**Cek**:
1. Jalur kipas dari **baterai via BMS + relay** (bukan step-down 5V)
2. Tegangan baterai 3S1P = 9–12.6V
3. Rating kontak relay harus mendukung arus kipas
4. Jika kipas butuh tepat 12V dan baterai drop ke 9V, tambahkan regulator 12V

### Pompa tidak kuat / restart ESP32

**Cek**:
1. Arus pompa: ~200–500 mA per pompa
2. Total: ESP32 (~500mA) + relay (4×70mA) + LED (up to 2A) + 2 pompa (~1A) = **~4A** → melebihi 3A
3. Solusi: kurangi LED brightness, atau ganti step-down ke **5V 5A**
4. Kapasitor 100µF/25V membantu meredam spike

### Baterai tidak mengisi / charger panas

**Cek**:
1. Pastikan charger **CC/CV 12.6V** (bukan boost biasa)
2. Cek arus charging tidak melebihi spesifikasi sel 18650
3. Cek polaritas koneksi ke BMS
4. Pastikan BMS mendukung charging (common-port / separate-port sesuai datasheet)
5. Jangan hubungkan boost 12V langsung ke baterai tanpa charger CC/CV

### Fuzzy demand tinggi tapi pompa tidak nyala

**Cek**:
1. `/fuzzy` → pastikan `Active: YES` (demand ≥ 40%)
2. `/status` → lihat apakah `PUMP1: OFF LOCKED`
3. Cek cooldown — jika baru timeout, tunggu 60 detik
4. Cek `autoMode` — jika manual, kirim `/auto`
5. Cek power lock — jika Pump2 atau Fan sedang aktif, Pump1 bisa ter-lock

---

## Updated System Specifications

| Parameter | Konfigurasi |
|---|---|
| Main Controller | ESP32 DevKit V1 |
| Battery | 3S1P 18650 |
| Battery Nominal Voltage | 11.1V |
| Battery Full Voltage | 12.6V |
| Battery Protection | BMS 3S 20A |
| Charging | 3S CC/CV 12.6V |
| USB-C Input | 5V |
| Boost Converter | 5V to 12V |
| Main Switch | Battery discharge path |
| Fan Supply | Protected battery output |
| Main Logic Supply | 5V DC-DC Step-Down |
| Recommended Step-Down | **5V 5A**, subject to load measurement |
| Capacitor | 100µF / 25V |
| Sensor Logic | 3.3V |
| I2C Bus | GPIO 21 / GPIO 22 |
| Sensor | 4 (BH1750, Soil, Water, DHT22) |
| Relay | 4 (LED Supply, Pump1, Pump2, Fan) |
| LCD | 1 (16x2 I2C) |
| GPIO dipakai | 10 |
| Frekuensi PWM | 1 kHz (8-bit) |
| Interval sensor utama | 500 ms |
| Interval DHT | 2000 ms |
| Interval Telegram poll | 2000 ms |
| Interval Telegram push | 30000 ms |
| Interval WiFi check | 10000 ms |
| Timeout pompa (auto) | 30000 ms |
| Cooldown pompa | 60000 ms |
| Fuzzy method | Mamdani + Centroid |
| Fuzzy start threshold | 40% |
| Fuzzy rule base | 9 rules (3×3) |
| Fuzzy output step | 1.0 |

---

## Lisensi & Kredit

- **Board**: ESP32 DevKit V1
- **Framework**: Arduino ESP32 Core v3.x
- **Bot**: [@Bergarden_bot](https://t.me/Bergarden_bot)
- **Power System**: Baterai 3S1P + USB-C charging + BMS 20A
- **Fuzzy**: Mamdani + Centroid (native C++, tanpa library tambahan)

---

## Roadmap

- [ ] OTA update via Arduino OTA
- [ ] Log ke SD card
- [ ] Dashboard web (ESPAsyncWebServer)
- [ ] Kontrol threshold via Telegram
- [ ] Multi-user (multiple chat_id)
- [ ] Auto-schedule relay (timer)
- [ ] Sensor pH + TDS
- [ ] Kamera ESP32-CAM
- [ ] Battery voltage monitoring (ADC)
- [ ] Deep sleep mode hemat baterai
- [ ] Level shifter I2C untuk LCD (proteksi GPIO)
- [ ] Regulator 12V terpisah untuk kipas (stabil)
- [ ] Kalibrasi membership function berdasarkan respons aktual
- [ ] Fuzzy Fan (suhu + kelembaban)
- [ ] Adaptive fuzzy berdasarkan jenis tanaman

---

**Revision Note**

Dokumentasi ini memperjelas kebutuhan kelistrikan dan proteksi sistem Smart Farm. Nilai arus, kemampuan converter, dan susunan terminal BMS harus diverifikasi melalui pengukuran serta datasheet komponen aktual sebelum implementasi akhir.

---

**Dibuat dengan ❤️ untuk pertanian otomatis**
