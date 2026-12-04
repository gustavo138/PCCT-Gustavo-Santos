# MotorWatch

Predictive maintenance dashboard for an electric motor monitored by an ESP32 WROOM
(MPU6050, DS18B20, AC current sensor), a Flask backend and a Chart.js frontend.

```
frontend/   Dashboard (single index.html, Chart.js from cdnjs)
backend/    Flask server: POST /api/ingest, GET /api/latest, GET /api/readings?range=1h|6h|24h|7d
firmware/   ESP32 sketch for Arduino IDE
```

## Run the backend
```bash
cd backend
python -m venv .venv && source .venv/bin/activate   # Windows: .venv\Scripts\activate
pip install -r requirements.txt
python app.py
```
Open `http://localhost:5000`. In **Settings**, turn off *Simulation mode* and set the
server URL (for example `http://192.168.1.10:5000`).

## Flash the ESP32
1. Install the libraries: Adafruit MPU6050, Adafruit Unified Sensor, OneWire, DallasTemperature.
2. Copy `firmware/motor_monitor/secrets.h.example` to `secrets.h` and fill in Wi-Fi and server IP.
3. Open `motor_monitor.ino`, select an ESP32 board and upload.

## Notes
- Without hardware the dashboard uses simulation mode and labels every value as simulated.
- Current is sent as `null` until `CURRENT_SENSOR_INSTALLED` is `true` and `CURRENT_A_PER_VOLT` is calibrated.
- Thresholds in the dashboard are demo defaults. Set them for your motor.
- History is stored in memory only and is lost when the server restarts.
