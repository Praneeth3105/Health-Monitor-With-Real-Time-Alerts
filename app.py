
import os
import time
import math
import threading
import collections
import csv
import io

from flask import (
    Flask,
    render_template,
    jsonify,
    request,
    Response
)

from dotenv import load_dotenv

import requests
import firebase_admin

from firebase_admin import credentials, db
from sklearn.ensemble import IsolationForest

# ==========================================
# CONFIGURATION
# ==========================================

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

load_dotenv(os.path.join(BASE_DIR, ".env"))

app = Flask(__name__)

DATABASE_URL = os.getenv("DATABASE_URL", "").strip()
DATA_PATH = os.getenv("DATA_PATH", "/health/latest")

BOT_TOKEN = os.getenv("BOT_TOKEN", "").strip()
CHAT_ID = os.getenv("CHAT_ID", "").strip()

FIREBASE_KEY = os.path.join(
    BASE_DIR,
    "firebase_key.json"
)

HIGH_BPM = 100
LOW_BPM = 60

ALERT_CONFIRMATION = 5
ALERT_RETRY_SECONDS = 30
STALE_SECONDS = 15

# ==========================================
# EXPERIMENTAL MACHINE LEARNING
# ==========================================

model = IsolationForest(
    random_state=42,
    contamination=0.05
)

model.fit([[x] for x in range(60, 101)])

# ==========================================
# APPLICATION STATE
# ==========================================

state = {
    "status": "Waiting for Firebase",
    "firebase": "CONNECTING",
    "bpm": None,
    "ecg": None,
    "temperature": None,
    "humidity": None,
    "lo_plus": None,
    "lo_minus": None,
    "ml": "Unavailable",
    "time": "--"
}

history = collections.deque(maxlen=3600)
alerts = collections.deque(maxlen=100)

lock = threading.Lock()

ref = None

# ==========================================
# SAFE NUMBER CONVERSION
# ==========================================

def number(value):

    try:
        value = float(value)

        if math.isfinite(value):
            return value

    except (TypeError, ValueError):
        pass

    return None

# ==========================================
# FIREBASE CONNECTION
# ==========================================

def connect_firebase():

    global ref

    try:

        if not DATABASE_URL:
            raise ValueError(
                "DATABASE_URL missing in .env"
            )

        if not os.path.exists(FIREBASE_KEY):
            raise FileNotFoundError(
                "firebase_key.json not found"
            )

        try:
            firebase_admin.get_app()

        except ValueError:

            cred = credentials.Certificate(
                FIREBASE_KEY
            )

            firebase_admin.initialize_app(
                cred,
                {
                    "databaseURL": DATABASE_URL
                }
            )

        ref = db.reference(DATA_PATH)

        print(
            "Firebase initialized:",
            DATA_PATH,
            flush=True
        )

        return True

    except Exception as e:

        print("Firebase Error:", e, flush=True)

        with lock:
            state.update({
                "firebase": "ERROR",
                "status": str(e),
                "bpm": None,
                "ml": "Unavailable"
            })

        ref = None

        return False

# ==========================================
# TELEGRAM NOTIFICATION
# ==========================================

def notify(message):

    success = False
    error = None

    try:

        if not BOT_TOKEN:
            raise ValueError(
                "BOT_TOKEN missing in .env"
            )

        if not CHAT_ID:
            raise ValueError(
                "CHAT_ID missing in .env"
            )

        url = (
            "https://api.telegram.org/bot"
            + BOT_TOKEN
            + "/sendMessage"
        )

        response = requests.post(
            url,
            json={
                "chat_id": CHAT_ID,
                "text": message
            },
            timeout=10
        )

        result = response.json()

        success = (
            response.ok
            and result.get("ok", False)
        )

        if not success:
            error = result.get(
                "description",
                "Telegram request failed"
            )

    except requests.RequestException:
        error = "Telegram network request failed"

    except Exception as e:
        error = str(e)

    with lock:

        alerts.appendleft({
            "message": message,
            "sent": success,
            "error": error,
            "time": time.strftime("%H:%M:%S")
        })

    if success:
        print("Telegram: Message sent")

    else:
        print("Telegram Error:", error)

    return success

# ==========================================
# TELEGRAM BACKGROUND WORKER
# ==========================================

def send_live_alert(status, row):

    bpm = row.get("bpm")
    temp = row.get("temperature")
    humidity = row.get("humidity")

    message = (
        "SMART ECG HEALTH MONITOR\n"
        "------------------------\n"
        f"Status: {status}\n"
        f"Estimated BPM: {bpm if bpm is not None else 'Unavailable'}\n"
        f"Ambient Temperature: {temp} C\n"
        f"Humidity: {humidity} %\n"
        f"Time: {row['time']}\n\n"
        "Educational prototype alert.\n"
        "Not a medical diagnosis."
    )

    return notify(message)

# ==========================================
# FIREBASE MONITORING WORKER
# ==========================================

def worker():

    global ref

    last_status = None
    confirmed_count = 0
    last_alert_status = None
    last_timestamp = None
    last_alert_attempt = 0

    while True:

        try:

            # Automatically reconnect Firebase

            if ref is None:

                if not connect_firebase():
                    time.sleep(5)
                    continue

            # Read latest ESP32 values

            d = ref.get()

            if not isinstance(d, dict) or not d:
                raise ValueError(
                    "Waiting for ESP32 Firebase data"
                )

            # Read all fields independently

            ecg = number(d.get("ecg"))
            bpm = number(d.get("bpm"))

            temperature = number(
                d.get("temperature")
            )

            humidity = number(
                d.get("humidity")
            )

            lo_plus = number(
                d.get("lo_plus")
            )

            lo_minus = number(
                d.get("lo_minus")
            )

            timestamp = number(
                d.get("timestamp")
            )

            # Firebase timestamp milliseconds
            # Convert into Unix seconds

            if timestamp is not None:

                if timestamp > 1e12:
                    timestamp /= 1000

            fresh = (
                timestamp is not None
                and abs(time.time() - timestamp)
                <= STALE_SECONDS
            )

            connected = (
                lo_plus == 0
                and lo_minus == 0
                and d.get("connected", True)
                is not False
            )

            bpm_valid = (
                connected
                and fresh
                and bpm is not None
                and 20 <= bpm <= 250
                and d.get("bpm_valid", True)
                is not False
            )

            # ==================================
            # SENSOR STATUS
            # ==================================

            if not fresh:

                status = "STALE DATA"

            elif not connected:

                status = "ELECTRODES DISCONNECTED"

            elif not bpm_valid:

                status = "WAITING FOR BPM"

            elif bpm > HIGH_BPM:

                status = "HIGH BPM"

            elif bpm < LOW_BPM:

                status = "LOW BPM"

            else:

                status = "NORMAL"

            # ==================================
            # EXPERIMENTAL ML PREDICTION
            # ==================================

            ml_result = "Unavailable"

            if bpm_valid:

                prediction = model.predict(
                    [[bpm]]
                )[0]

                if prediction == -1:

                    ml_result = (
                        "Outside synthetic baseline"
                    )

                else:

                    ml_result = (
                        "Within synthetic baseline"
                    )

            # ==================================
            # DASHBOARD VALUES
            # ==================================

            row = {
                "bpm": round(bpm, 1)
                if bpm_valid else None,

                "ecg": ecg,

                "temperature": temperature,

                "humidity": humidity,

                "status": status,

                "ml": ml_result,

                "time": time.strftime("%H:%M:%S")
            }

            with lock:

                state.update(row)

                state.update({
                    "firebase": "CONNECTED",
                    "lo_plus": lo_plus,
                    "lo_minus": lo_minus,
                    "connected": connected,
                    "bpm_valid": bpm_valid,
                    "data_fresh": fresh,
                    "timestamp": timestamp
                })

            # Never count old readings as new

            if not fresh:

                confirmed_count = 0
                last_status = None

                time.sleep(1)
                continue

            if timestamp == last_timestamp:

                time.sleep(1)
                continue

            last_timestamp = timestamp

            with lock:
                history.append(row.copy())

            # ==================================
            # SERIAL / TERMINAL OUTPUT
            # ==================================

            print(
                f"ECG: {ecg} | "
                f"BPM: {row['bpm']} | "
                f"Temp: {temperature} C | "
                f"Humidity: {humidity}% | "
                f"Status: {status}",
                flush=True
            )

            # ==================================
            # AUTOMATIC ALERT CONFIRMATION
            # ==================================

            if status == last_status:

                confirmed_count += 1

            else:

                confirmed_count = 1
                last_alert_attempt = 0

            last_status = status

            alert_statuses = (
                "HIGH BPM",
                "LOW BPM",
                "ELECTRODES DISCONNECTED"
            )

            should_alert = (
                status in alert_statuses
                or (
                    status == "NORMAL"
                    and last_alert_status
                    in alert_statuses
                )
            )

            retry_ready = (
                time.monotonic()
                - last_alert_attempt
                >= ALERT_RETRY_SECONDS
                or last_alert_attempt == 0
            )

            if (
                confirmed_count
                >= ALERT_CONFIRMATION
                and status != last_alert_status
                and should_alert
                and retry_ready
            ):

                last_alert_attempt = time.monotonic()

                success = send_live_alert(
                    status,
                    row
                )

                if success:
                    last_alert_status = status

        except Exception as e:

            print(
                "Monitoring Error:",
                e,
                flush=True
            )

            with lock:

                state.update({
                    "firebase": "WAITING / ERROR",
                    "status": str(e),
                    "bpm": None,
                    "ml": "Unavailable",
                    "data_fresh": False
                })

            confirmed_count = 0
            last_status = None

            ref = None

            time.sleep(3)

        time.sleep(1)

# ==========================================
# WEB DASHBOARD
# ==========================================

@app.get("/")
def index():

    return render_template("index.html")

# ==========================================
# LIVE DATA API
# ==========================================

@app.get("/data")
def data():

    with lock:

        return jsonify(
            state=dict(state),
            history=list(history)[-120:],
            alerts=list(alerts)
        )

# ==========================================
# TELEGRAM DEMO ALERTS
# ==========================================

@app.post("/test")
def test():

    body = request.get_json(silent=True) or {}

    mode = body.get("mode")

    messages = {

        "high": (
            "DEMO: HIGH HEART RATE\n"
            "Simulated BPM: 135\n"
            "Status: HIGH BPM"
        ),

        "low": (
            "DEMO: LOW HEART RATE\n"
            "Simulated BPM: 48\n"
            "Status: LOW BPM"
        ),

        "normal": (
            "DEMO: NORMAL HEART RATE\n"
            "Simulated BPM: 78\n"
            "Status: NORMAL"
        ),

        "disconnect": (
            "DEMO: ECG ELECTRODES DISCONNECTED\n"
            "Check electrode connections."
        ),

        "test": (
            "TELEGRAM CONNECTION TEST\n"
            "Smart ECG Health Monitor\n"
            "Python notification system is running."
        )
    }

    if mode not in messages:

        return jsonify(
            error="Invalid test mode"
        ), 400

    success = notify(messages[mode])

    with lock:

        error = (
            alerts[0].get("error")
            if alerts else None
        )

    return jsonify(
        sent=success,
        error=error
    )

# ==========================================
# CSV DATA EXPORT
# ==========================================

@app.get("/csv")
def export():

    output = io.StringIO()

    fields = [
        "time",
        "bpm",
        "ecg",
        "temperature",
        "humidity",
        "status",
        "ml"
    ]

    writer = csv.DictWriter(
        output,
        fieldnames=fields,
        extrasaction="ignore"
    )

    writer.writeheader()

    with lock:
        writer.writerows(list(history))

    return Response(
        output.getvalue(),
        mimetype="text/csv",
        headers={
            "Content-Disposition":
            "attachment; filename=health.csv"
        }
    )

# ==========================================
# START APPLICATION
# ==========================================

if __name__ == "__main__":

    print("=" * 50)
    print("SMART ECG HEALTH MONITOR")
    print("=" * 50)

    print("Firebase URL:", DATABASE_URL)
    print("Firebase Path:", DATA_PATH)

    print(
        "Telegram Configured:",
        bool(BOT_TOKEN and CHAT_ID)
    )

    print("Dashboard: http://127.0.0.1:5000")
    print("=" * 50)

    threading.Thread(
        target=worker,
        daemon=True
    ).start()

    app.run(
        host="127.0.0.1",
        port=5000,
        debug=False,
        use_reloader=False,
        threaded=True
    )
