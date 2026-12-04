"""MotorWatch backend: receives ESP32 readings and serves the dashboard.

Run:  python app.py   (listens on 0.0.0.0:5000)
Readings are kept in memory only; restarting the server clears history.
"""
import time
from collections import deque
from pathlib import Path

from flask import Flask, jsonify, request, send_from_directory

FRONTEND = Path(__file__).resolve().parent.parent / "frontend"
app = Flask(__name__, static_folder=None)

READINGS = deque(maxlen=50_000)  # each item: dict with ts (ms), temp_c, vib_ms2, gyro_rads, current_a
FIELDS = ("temp_c", "vib_ms2", "gyro_rads", "current_a")
RANGES_S = {"1h": 3600, "6h": 21600, "24h": 86400, "7d": 604800}


@app.after_request
def cors(resp):
    resp.headers["Access-Control-Allow-Origin"] = "*"
    resp.headers["Access-Control-Allow-Headers"] = "Content-Type"
    resp.headers["Cache-Control"] = "no-store"
    return resp


def number_or_none(v):
    if v is None or isinstance(v, bool):
        return None
    try:
        return float(v)
    except (TypeError, ValueError):
        return None


@app.post("/api/ingest")
def ingest():
    body = request.get_json(silent=True)
    if not isinstance(body, dict):
        return jsonify(error="Send a JSON object"), 400
    item = {k: number_or_none(body.get(k)) for k in FIELDS}
    if all(item[k] is None for k in FIELDS):
        return jsonify(error="No valid sensor fields received"), 400
    item["ts"] = int(time.time() * 1000)  # server time, ms
    READINGS.append(item)
    return jsonify(ok=True)


@app.get("/api/latest")
def latest():
    # Empty object means "server reachable, no readings yet" (dashboard shows No data)
    return jsonify(READINGS[-1] if READINGS else {})


@app.get("/api/readings")
def readings():
    span = RANGES_S.get(request.args.get("range", "1h"), 3600) * 1000
    since = int(time.time() * 1000) - span
    return jsonify([r for r in READINGS if r["ts"] >= since])


@app.get("/")
def index():
    return send_from_directory(FRONTEND, "index.html")


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
