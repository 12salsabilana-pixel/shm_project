from flask import Flask, render_template, jsonify, request
import threading
import json

app = Flask(__name__)

data_lock = threading.Lock()

sensor_data = {
    "temperature": 0,
    "bpm":         0,
    "motion":      0,
    "ax":          0,
    "ay":          0,
    "az":          0,
    "buzzer":      "OFF"
}

@app.route("/")
def index():
    return render_template("index.html")

@app.route("/data")
def data():
    with data_lock:
        return jsonify(sensor_data.copy())

# Endpoint untuk terima data dari sender.py di laptop
@app.route("/update", methods=["POST"])
def update():
    global sensor_data
    try:
        data = request.get_json()
        if data:
            with data_lock:
                sensor_data.update(data)
            return jsonify({"status": "ok"}), 200
        return jsonify({"status": "error", "msg": "no data"}), 400
    except Exception as e:
        return jsonify({"status": "error", "msg": str(e)}), 500

if __name__ == "__main__":
    import os
    port = int(os.environ.get("PORT", 5000))
    app.run(host="0.0.0.0", port=port, debug=False)