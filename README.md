# Smart ECG Monitoring and Wireless Patient Data Transmission System

An educational IoT ECG monitoring prototype using an ESP32, AD8232 ECG sensor and DHT11. The ESP32 estimates heart rate and transmits periodic sensor readings to Firebase Realtime Database. A Python Flask application displays the readings, performs experimental BPM anomaly detection and sends Telegram notifications.

## Features

- ECG raw ADC readings and estimated BPM
- Electrode lead-off detection
- Ambient temperature and humidity monitoring
- Authenticated Firebase Realtime Database updates
- Responsive Flask dashboard with ECG and BPM trends
- Experimental Isolation Forest anomaly detection
- Threshold-based Telegram notifications and labeled demo messages
- CSV export of recent readings

## Hardware and pin connections

### AD8232 to ESP32

| AD8232 | ESP32 |
| --- | --- |
| 3.3V | 3V3 |
| GND | GND |
| OUTPUT | GPIO 34 |
| LO+ | GPIO 32 |
| LO− | GPIO 33 |
| SDN | Leave unconnected |

### DHT11 to ESP32

| DHT11 | ESP32 |
| --- | --- |
| VCC | 3V3 |
| DATA | GPIO 4 |
| GND | GND |

## System architecture

```mermaid
flowchart LR
  A[AD8232 ECG] --> C[ESP32]
  B[DHT11] --> C
  C --> D[Firebase RTDB]
  D --> E[Python Flask]
  E --> F[Web dashboard]
  E --> G[Isolation Forest]
  G --> F
  E --> H[Telegram notifications]
```

## Technologies

- ESP32 and Arduino IDE
- AD8232, DHT11
- Firebase Authentication and Realtime Database
- Python, Flask, Firebase Admin SDK, scikit-learn, requests, python-dotenv
- HTML, CSS, JavaScript
- Telegram Bot API

## Project structure

```text
HealthMonitor/
├── ESP32/
│   └── HealthMonitor.ino
├── templates/
│   └── index.html
├── app.py
├── requirements.txt
├── .env.example
├── .gitignore
└── README.md
```

Local-only files: `.env`, `firebase_key.json`, and the Python virtual environment.

## Setup

### ESP32

1. Install the ESP32 board support in Arduino IDE.
2. Install the Adafruit DHT sensor library, Adafruit Unified Sensor and ArduinoJson (v7 for the provided JsonDocument code).
3. Configure the sketch with your Wi-Fi credentials, Firebase project URL, Web API key, dedicated device account and trusted CA certificate chain. Keep credentials local and use authenticated database rules.
4. Upload the sketch to the ESP32 and verify updates at `/health/latest`.

### Python dashboard (Windows PowerShell)

Python 3.11 is recommended. From the project directory:

```powershell
py -3.11 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
Copy-Item .env.example .env
```

Edit `.env` with your own database URL and Telegram credentials. Download a Firebase service account key from your Firebase project settings, save it locally as `firebase_key.json` next to `app.py`, and ensure it has the required access. Start a conversation with your Telegram bot before sending a test.

| Environment variable | Purpose |
| --- | --- |
| DATABASE_URL | Your Realtime Database URL |
| DATA_PATH | Latest readings path; default `/health/latest` |
| BOT_TOKEN | Telegram bot token |
| CHAT_ID | Telegram recipient chat ID |

Start the server:

```powershell
.\.venv\Scripts\python.exe app.py
```

Open <http://127.0.0.1:5000>. The application must remain running for live Telegram notifications.

## Machine learning and alerts

An Isolation Forest model is trained at startup on 41 synthetic BPM values (60–100). When a fresh, valid estimated BPM is received, the model labels it as within or outside the synthetic baseline. It does not use the full ECG waveform or predict disease.

The separate rule-based notification logic uses five consecutive fresh readings before eligible status-change alerts. The demo buttons send labeled Telegram test messages without replacing live sensor data.

## API

| Method | Endpoint | Purpose |
| --- | --- | --- |
| GET | / | Dashboard |
| GET | /data | Current state, recent history and alerts |
| POST | /test | Telegram demo notification |
| GET | /csv | Export recent readings |

## Security and limitations

- Never commit the real environment file, Firebase service account key, bot token, Wi-Fi password, or Firebase device password. If credentials are written directly inside the Arduino sketch, replace them with placeholders before committing; alternatively move them into a local ignored secrets header and update the sketch to include it.
- Keep Firebase access restricted and use TLS certificate verification.
- Do not commit actual patient data or exported personal readings.
- The ECG chart is a low-rate sensor trend, not a clinical ECG waveform. History and alerts are stored in memory by the Python application.
- DHT11 measures ambient temperature and humidity, not body temperature.
- BPM estimation, anomaly detection and notifications are unvalidated educational features, not medical diagnosis or emergency monitoring.
- With body electrodes attached, use an isolated battery-powered arrangement; never connect a non-isolated mains supply or USB equipment.
