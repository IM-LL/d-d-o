# Ghayth Al Dhafra

Low-cost farm water sensor with a weather-style app for Al Dhafra farmers.
Team: dìdào | Track 1: Environment

## The problem
Farmers in Al Dhafra (UAE) often find out about a water shortage only after
their date palms and crops are already stressed. Heat, salty water and falling
groundwater make it worse.

## What we are building

```
 Sensor probe  -->  ESP32  -->  Firebase  -->  Website (phone-friendly)
 (soil, heat,       (reads      (cloud         (color + sentence
  tank level)        and sends)  database)       + 7-day outlook)
                       |
                       +-- USB cable backup -->  Website
```

## Folders
- `firmware/`  ESP32 code
- `web/`       website
- `docs/`      screenshots, test notes, feedback

## Data format
The ESP32 sends this every few seconds:

```json
{
  "farmId": "liwa_01",
  "zone": "Liwa Oasis",
  "moisture": 22,
  "tank": 34,
  "temp": 43.2,
  "ec": 11.4,
  "timestamp": 1734259200
}
```

| Field      | Meaning                  | Unit      |
|------------|--------------------------|-----------|
| moisture   | soil wetness             | 0-100 %   |
| tank       | water left in tank       | 0-100 %   |
| temp       | air temperature          | degrees C |
| ec         | water/soil salt level    | dS/m      |
| timestamp  | time of reading          | seconds   |

Firebase path: `/farms/aldhafra_node_01`

## Status rules

| Status   | Color | When                                     |
|----------|-------|------------------------------------------|
| Good     | green | moisture > 25, tank > 45, ec < 9         |
| Watch    | amber | moisture 18-25, tank 23-45, or ec 9-12.4 |
| Critical | red   | moisture <= 17, tank <= 22, or ec >= 12.5|

## Main screen (sketch)

```
+--------------------------------+
|  Liwa Oasis            EN | ع  |
|                                |
|        [  RED CIRCLE  ]        |
|        Water is low.           |
|        Act now.                |
|                                |
|  Soil 17%   Tank 20%   43 C    |
|                                |
|  Next 7 days:                  |
|  M  T  W  T  F  S  S           |
|  #  #  #  #  #  #  #          |
|                                |
|  [ Ask for help ]              |
+--------------------------------+
```

Rules for the screen:
- One big color, one plain sentence
- Big text, few words, icons
- Arabic and English
- Works on a phone

## Plan
- 10 Dec: plan, repo, screen design, data format
- 11 Dec: Firebase + website with fake data
- 12 Dec: live sensor data + USB backup
- 13 Dec: shortage rules + 6 zones + help list
- 14 Dec: test with real people, fix problems, record video
- 15 Dec: submit
