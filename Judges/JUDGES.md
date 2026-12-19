# dìdào (地道) — Judges' Guide

**Desert Farm Intelligence.** A sensor unit pushes live soil, water and air readings from an ESP32 to a web dashboard. The dashboard adds a 7-day water reserve forecast and a response hub where government, private and community partners can each be sent a specific action when a farm is in trouble.

| | |
|---|---|
| Live demo | https://didao-smart-agri.base44.app/ |
| Pitch deck | https://canva.link/welcome-to-didao |
| Code | https://github.com/IM-LL/d-d-o |
| Final firmware | `Final Code/esp3222.ino` |

---

## 1. Hardware: the system working

### The finished field unit (media folder)



*The finished unit in a custom pink enclosure with the dìdào logo. The soil moisture probe and the pH probe come out of the bottom, and the DHT22 air sensor hangs on a cable at the left.*

![The field unit sitting on the soil of a potted plant](media folder)

*The unit placed on the soil of a potted plant. The lid has a dune-shaped relief and the side has a palm-tree engraving.*

![Inside the unit with the lid removed](media folder)

*Lid removed: the ESP32 and wiring on a breadboard, the pH interface board with its BNC connector (green power LED on) and the sensor cables.*

### The dashboard receiving the unit's readings

These three photos show the dashboard displaying readings from the unit. The **Live telemetry** section is titled "Live channels from the esp32-01 field node", and the badge beside it shows the time of the last measurement received. The values differ from photo to photo because they are real, changing readings.



| Card | Photo A | Photo B | Photo C | Source |
|---|---|---|---|---|
| Soil moisture | 22.8 % | 22.9 % | 22.8 % | Soil sensor (GPIO 34) |
| Water quality (TDS) | 420.9 ppm | 421.8 ppm | 422 ppm | TDS sensor (GPIO 32) |
| Canopy temperature | 20.9 °C | 20.9 °C | 20.9 °C | DHT22 (GPIO 4) |
| Air humidity | 55.8 % | 55.7 % | 55.2 % | DHT22 (GPIO 4) |
| Soil pH | 9.0 | 9.0 | 9.0 | pH sensor (GPIO 35) |
| Tank reserve | 82 % | 82 % | 82 % | **Not a sensor:** fixed demo value (see section 5) |

The soil moisture, TDS and pH cards carry the label **"Estimated · uncalibrated"** on the dashboard itself.

### Earlier prototype

![Early bench prototype with an Arduino-type board](media folder)

*Early bench prototype: an Arduino-type board on a breadboard, connected to a laptop over USB, with the capacitive soil moisture sensor, the pH probe (in a cup of soil) and the DHT22. The final unit replaced this with the ESP32 sending data straight to the cloud.*

### Components

| Part | Pin | Measures |
|---|---|---|
| ESP32 dev board | – | Microcontroller with Wi-Fi |
| Capacitive soil moisture sensor v2.0 | GPIO 34 | Soil moisture (raw ADC, shown as a percentage) |
| Analog pH probe with interface board (BNC) | GPIO 35 | Soil pH (voltage converted to an estimate) |
| Analog TDS sensor | GPIO 32 | Water salinity (TDS, ppm) |
| DHT22 | GPIO 4 | Air temperature and humidity |

---

## 2. How it works: data flow

```mermaid
flowchart LR
    S1["Soil moisture<br/>GPIO 34"] --> E
    S2["pH sensor<br/>GPIO 35"] --> E
    S3["TDS sensor<br/>GPIO 32"] --> E
    S4["DHT22<br/>GPIO 4"] --> E
    E["ESP32<br/>average 20 samples<br/>convert to units<br/>build JSON"] -->|"HTTPS POST every 10 s<br/>header x-device-key"| API["Base44 backend<br/>receive-telemetry route"]
    API --> UI["dìdào dashboard<br/>refreshes every 5 s"]
    UI --> F["7-day reserve forecast"]
    UI --> H["Action Hub<br/>ADAFSA / DesertBloom / Emirates Grow Fund"]
```

Plain-text version of the same flow:

```
[Sensors] -> [ESP32] --Wi-Fi / HTTPS--> [Base44 backend] -> [Web dashboard]
 4 inputs     averages,   JSON, every     checks device     live cards,
              converts    10 seconds      key, stores       7-day forecast,
                                          the reading       Action Hub
```

**JSON sent by the device** (one POST every 10 seconds, the firmware treats HTTP `201` as accepted):

```json
{
  "device_id": "esp32-01",
  "soil_raw": 0,
  "soil_moisture_percent": 0.0,
  "ph_raw": 0,
  "ph_voltage": 0.000,
  "ph_estimated": 0.00,
  "tds_raw": 0,
  "tds_voltage": 0.000,
  "tds_ppm": 0.0,
  "temperature_c": 0.00,
  "humidity_percent": 0.00
}
```

All numbers above are placeholders to show the structure. `temperature_c` and `humidity_percent` are only included when the DHT22 reading is valid.

---

## 3. Technical notes

### How the firmware works (`Final Code/esp3222.ino`)

1. **Setup:** starts the Serial Monitor at 115200 baud, sets the ADC to 12 bits with 11 dB attenuation on the three analog pins, starts the DHT22 and connects to Wi-Fi.
2. **Loop (every 10 seconds):** reads each analog sensor as the **average of 20 samples** to reduce noise, reads the DHT22, converts the values, prints everything to the Serial Monitor, then builds the JSON.
3. **Conversions**
   - Soil: `raw / 4095 × 100`, an ADC percentage (not true volumetric moisture).
   - pH: `7 + (1.65 − voltage) / 0.15`, limited to 0–14. This is an uncalibrated estimate.
   - TDS: a cubic polynomial of the sensor voltage used for common Gravity-style analog TDS modules, multiplied by 0.5 and never below 0.
4. **DHT22 check:** temperature and humidity must be real numbers within range (−40 to 80 °C, 0 to 100 %). Otherwise they are left out of the payload instead of sending bad data.
5. **Upload:** reconnects Wi-Fi if it dropped, sends an HTTPS POST with the `x-device-key` header, prints the status code and the server's response, and reports success only on `201`.

### How to run it

1. Install the **Arduino IDE**, the **ESP32 board package**, and the **DHT sensor library** by Adafruit (with the Adafruit Unified Sensor library it asks for).
2. Wire the sensors to the pins in the components table above.
3. Open `Final Code/esp3222.ino` and fill in your own `WIFI_SSID`, `WIFI_PASSWORD` and `API_KEY` at the top of the file.
4. Choose your ESP32 board and port, upload, and open the Serial Monitor at **115200 baud**.
5. After each reading you should see `HTTP status: 201` and `Reading accepted!`.
6. Open https://didao-smart-agri.base44.app/ and choose **Live ESP32** in the header. The cards fill with the unit's readings.

### Repository layout

| Path | Purpose |
|---|---|
| `Final Code/` | Final ESP32 firmware that sends data directly to the cloud |
| `arduino/` | Earlier sensor sketches (soil and pH) |
| `python/` | Earlier telemetry bridge that reads sensor data and sends it on |
| `README.md` | Project overview |
| `media/` | Photos used in this file |

---

## 4. Novelty

| What is new | Where to see it |
|---|---|
| **From sensor reading to a response in one chain.** Readings feed a reserve forecast. When a farm moves to *Watch* or *Critical*, three kinds of responders (government, private agritech, community) each get one specific action to dispatch. | Dashboard → **Action Hub** |
| **Response measured in water, not activity.** Each dispatch adds its reserve uplift (+18 %, +14 %, +9 %) to the 7-day projection and is written to an action ledger. | Dashboard → **Forecast** and **Action ledger** |
| **Built for UAE desert farms.** Al Ain / Al Dhafra setting, ADAFSA and local partners, salinity (TDS) as a main signal, and an English / Arabic switch. | Language switch (EN / العربية) in the header |
| **Honest data labelling.** Uncalibrated channels are labelled *Estimated · uncalibrated* on the dashboard, and the firmware calls the soil value an "ADC percentage". | Dashboard cards (photos above), Serial Monitor output |
| **Careful edge code.** 20-sample averaging, DHT22 validation before upload, Wi-Fi reconnect, and success reported only on a confirmed `201`. | `Final Code/esp3222.ino` |
| **Scenario switch.** The sensor input in the header lets judges compare *Wet soil*, *Dry sand* and *Live ESP32*, so the full response flow can be tried without the hardware. | Dashboard header |

---

## 5. What is real and what is simulated

| Part | Status | Notes |
|---|---|---|
| Soil moisture, pH and TDS readings from the ESP32 | **Live** | Real sensors and real ADC readings (photos in section 1) |
| DHT22 temperature and humidity | **Live** | Sent only when the reading is valid |
| Upload from the ESP32 to the Base44 backend over HTTPS | **Live** | Firmware reports success on `201` |
| Dashboard live cards | **Live** when *Live ESP32* is selected and the unit is powered | Fills only while the unit is sending data |
| Soil moisture % | **Live but uncalibrated** | ADC percentage, not true volumetric moisture |
| pH value | **Live but uncalibrated** | Demonstration estimate, needs buffer-solution calibration |
| TDS ppm | **Live but uncalibrated** | Generic module formula, needs calibration solution |
| Tank reserve (82 %) | **Simulated** | No tank level sensor is connected |
| 7-day reserve forecast | **Simulated** | Modelled projection, not trained on real farm history |
| Action Hub dispatch and action ledger | **Simulated** | Demonstration only; no real tanker or partner is contacted |
| Regional AI shortage scanner (Liwa Oasis, Madinat Zayed, Ghayathi, Al Mirfa) | **Concept** | Described in the pitch, not running on real regional data |
| *Wet soil* and *Dry sand* scenarios | **Simulated** | Preset data for demonstration |
| Farm profile (Al Ain Sector 04, 12.4 ha, 4 field nodes) | **Sample** | Only one physical node exists (`esp32-01`) |

**Known limitations**
- Wi-Fi certificate checking is switched off in the firmware (`setInsecure()`) for testing. It must be replaced with proper TLS before real deployment.
- The three analog sensors are uncalibrated, so absolute values should not yet be used for real irrigation decisions.

---

