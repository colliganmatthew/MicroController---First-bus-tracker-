import requests
import json

# ─── Config ───────────────────────────────────────────────────────────────────
# Sign up free at https://developer.transportapi.com
# Free tier: 1000 requests/day
TRANSPORT_API_APP_ID  = "4986ea46"
TRANSPORT_API_APP_KEY = "09e5594b6f320997976ca806dca136e3"
STOP_ATCO             = "0100BRP90207"

url = f"https://transportapi.com/v3/uk/bus/stop/{STOP_ATCO}/live.json"
params = {
    "app_id":  TRANSPORT_API_APP_ID,
    "app_key": TRANSPORT_API_APP_KEY,
    "group":   "no",
    "nextbuses": "yes",
    "limit":   10
}

print("=== Bristol Bus Stop Departure Test ===")
print(f"Stop ATCO: {STOP_ATCO}")
print(f"URL: {url}\n")

try:
    response = requests.get(url, params=params, timeout=10)
    print(f"HTTP Status: {response.status_code}\n")

    if response.status_code == 200:
        data = response.json()

        # Print raw JSON so you can inspect the structure
        print("=== Raw JSON ===")
        print(json.dumps(data, indent=2)[:3000])
        print("\n...(truncated if long)...\n")

        # Parse departures
        departures = data.get("departures", {}).get("all", [])

        if not departures:
            print("No departures found.")
        else:
            print("=== Departures ===")
            print(f"{'Line':<6} {'Destination':<25} {'Aimed':<8} {'Expected':<8}")
            print("-" * 55)

            for dep in departures:
                line     = dep.get("line_name", "?")
                dest     = dep.get("direction", "Unknown")
                aimed    = dep.get("aimed_departure_time", "--:--") or "--:--"
                expected = dep.get("expected_departure_time", "") or ""
                display  = expected if expected and expected != aimed else "On time"

                print(f"{line:<6} {dest:<25} {aimed:<8} {display:<8}")
    else:
        print(f"Error: {response.text[:500]}")

except requests.exceptions.RequestException as e:
    print(f"Request failed: {e}")