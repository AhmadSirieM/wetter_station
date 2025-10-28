import requests
import json
import os
from datetime import datetime, timedelta
from dotenv import load_dotenv
from groq import Groq  # Install via: pip install groq only AI with free API that i found


# Load environment variables
#load_dotenv(dotenv_path="/homeassistant/blueprints/my_python_scripts/my_info.env")
# Always load .env from the script's directory
script_dir = os.path.dirname(os.path.abspath(__file__))
dotenv_path = os.path.join(script_dir, 'my_info.env')  # or '.env' if that's your filename
load_dotenv(dotenv_path)
# ======== CONFIGURATION ========
HA_URL = os.getenv("HA_URL")
HA_TOKEN = os.getenv("HA_TOKEN")
GROQ_API_KEY = os.getenv("GROQ_API_KEY")  
email_url = f"{HA_URL}/api/services/notify/{EMAIL_SERVICE}"
# Sensors to summarize
SENSORS = {
    "temperature": "sensor.esp32_sht40_sensor_esp32_sht40_temperature",
    "humidity": "sensor.esp32_sht40_sensor_esp32_sht40_humidity",
    "pressure": "sensor.esp32_sht40_sensor_esp32_sht40_pressure",
}

HEADERS = {"Authorization": f"Bearer {HA_TOKEN}", "Content-Type": "application/json"}

#  Fetch sensor history for last 24h
def get_sensor_history(entity_id):
    try:
        end = datetime.now()
        start = end - timedelta(hours=24)
        url = f"{HA_URL}/api/history/period/{start.isoformat()}?filter_entity_id={entity_id}"
        response = requests.get(url, headers=HEADERS, timeout=15)
        response.raise_for_status()
        data = response.json()
        return data[0] if data else []
    except Exception as e:
        print(f"Error fetching {entity_id}: {e}")
        return []

def calculate_stats(values):
    """Calculate min, max, avg from list of (timestamp, value)"""
    if not values:
        return None
    nums = [v for t, v in values]
    return {
        "min": round(min(nums), 2),
        "max": round(max(nums), 2),
        "avg": round(sum(nums) / len(nums), 2),
        "count": len(nums)
    }

def format_sensor_data():
    all_data = {}
    for name, entity_id in SENSORS.items():
        data = get_sensor_history(entity_id)
        if data:
            values = []
            for x in data:
                try:
                    v = float(x["state"])
                    t = x.get("last_changed")
                    if t:
                        values.append((t, v))
                except (ValueError, TypeError):
                    continue
            stats = calculate_stats(values)
            if stats:
                all_data[name] = stats
    return all_data

#  Summarize using Groq (Llama 3)
def summarize_data(data):
    if not data:
        return "No sensor data available for analysis."

    if not GROQ_API_KEY:
        return "ERROR: GROQ_API_KEY is missing in environment variables."

    client = Groq(api_key=GROQ_API_KEY)

    prompt = f"""
You are an AI assistant analyzing indoor environmental data.
Below are 24-hour summary statistics (min, max, average) for key sensors.

Please:
- Summarize today's indoor conditions
- Interpret what the values mean for comfort
- Compare to typical conditions in Vienna (e.g., comfortable temp: 20–24°C, humidity: 40–60%)
- Keep it friendly, concise, and insightful

Sensor Summary:
{json.dumps(data, indent=2)}
"""

    try:
        response = client.chat.completions.create(
            model="llama-3.1-8b-instant",
            messages=[
                {"role": "system", "content": "You are a helpful smart home analyst in Vienna."},
                {"role": "user", "content": prompt}
            ],
            max_tokens=500,  # reduced
            temperature=0.7,
        )
        return response.choices[0].message.content.strip()
    except Exception as e:
        return f"Error calling Groq API: {e}"
        
#  Send summary to Home Assistant
def send_summary(summary):
    try:
        # Persistent notification
        requests.post(
            f"{HA_URL}/api/services/persistent_notification/create",
            headers=HEADERS,
            json={"title": "Daily AI Weather Summary", "message": summary},
            timeout=10
        )
        # Email
        if EMAIL_SERVICE:
            print(f" Sending email via service: {EMAIL_SERVICE}")
            email_resp = requests.post(
                f"{HA_URL}/api/services/notify/gmail_notify",
                headers=HEADERS,
                json={
                    "title": f"🌤️ Daily Room Weather Report - {datetime.now().strftime('%Y-%m-%d')}",
                    "message": summary,
                },
                timeout=15
            )
            print(f" Email service response: {email_resp.status_code}")
            if email_resp.status_code != 200:
                print(f" Email error details: {email_resp.text}")
        else:
            print(" EMAIL_SERVICE not set — skipping email.")
    except Exception as e:
        print(f"Error sending summary: {e}")

# Main execution
if __name__ == "__main__":
    print("Starting weather station analysis...")

    if not GROQ_API_KEY:
        print("ERROR: GROQ_API_KEY not found! Please add it to your .env file.")
        exit(1)

    print("Fetching sensor data...")
    sensor_data = format_sensor_data()

    if not sensor_data or all(len(v) == 0 for v in sensor_data.values()):
        print("No valid sensor data found!")
        exit(1)

    print("Generating AI summary using Groq (Llama 3)...")
    summary = summarize_data(sensor_data)

    print(f"Generated summary:\n{summary}\n")
    send_summary(summary)
    print("Done!")