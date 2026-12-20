# AgriTrack RFID

An end-to-end **FEFO (First-Expired, First-Out)** crop batch and expiry tracking system built with **Supabase (PostgreSQL + Auth)**, a responsive single-file **web dashboard**, and **ESP32 + RC522 RFID** firmware.

> **Live Demo:** `(https://crop-tracker.netlify.app/)` *(Read-only mode available without login; includes a built-in RFID scan simulator.)*

## Features

- **FEFO Dashboard:** Tracks active crop batches sorted by earliest expiry date, with live KPIs (*Active In Storage*, *Expiring Soon ≤ 3 days*, *Expired*, *Dispatched*), search, and status filters.
- **Crop Database:** Master list of crops with default shelf-life days and ideal storage temperatures used to auto-calculate expiry dates on batch registration.
- **RFID Scan Simulator:** Mimics an ESP32 + RC522 + DHT22 scan directly in the browser, calls the live `process_rfid_scan` RPC endpoint, and visualizes LED/OLED alerts and JSON payloads.
- **Scan Audit Logs:** Chronological history of `INTAKE`, `CHECK`, and `DISPATCH` events with temperature and humidity readings.
- **Auth & Security:** Uses **Supabase Auth** (email/password login) paired with **Row Level Security (RLS)** so only authenticated users can modify data.

## Project Structure

```text
agritrack-rfid/
├── web/
│   └── index.html          # FEFO dashboard, login overlay, and scan simulator
├── database/
│   ├── 01_schema.sql       # crops, batches, and scan_logs tables
│   ├── 02_seed.sql         # Sample crops and test batches
│   ├── 03_rpc_scan.sql     # process_rfid_scan() PostgreSQL RPC function
│   └── 04_rls.sql          # Row Level Security policies
├── firmware/
│   └── agritrack_esp32.ino # ESP32 + RC522 + DHT22 + DS3231 + OLED sketch (WIP)
├── .gitignore
└── README.md
```

## Software Setup

1. **Create a Supabase project** and run the SQL files in `database/` in order inside the **SQL Editor**:
   1. `01_schema.sql`
   2. `02_seed.sql`
   3. `03_rpc_scan.sql`
   4. `04_rls.sql`
2. **Create an admin user:** In Supabase, go to **Authentication → Users → Add user**, create an email/password account with **Auto Confirm User** checked, and optionally disable public signups under **Sign In / Providers**.
3. **Configure the web app:** Open `web/index.html` and set `SUPABASE_URL` and `SUPABASE_ANON_KEY` (publishable key) to your project's values from **Project Settings → API Keys**.
4. **Run or deploy:** Open `web/index.html` locally in any browser, or drag and drop the `web/` folder onto [Netlify Drop](https://app.netlify.com/drop) for a free HTTPS link.

## Hardware Firmware *(Work in Progress)*

The ESP32 firmware in `firmware/agritrack_esp32.ino` is written and ready for hardware assembly and bench testing.

### Components & Wiring (ESP32 DevKit)

| Component | Pin | ESP32 GPIO | Notes |
|---|---|---|---|
| **RC522** | 3.3V / GND | 3.3V / GND | **Do not connect RC522 to 5V** |
| **RC522** | SDA (SS) | GPIO 5 | SPI Chip Select |
| **RC522** | SCK / MOSI / MISO | GPIO 18 / 23 / 19 | Default VSPI pins |
| **RC522** | RST | GPIO 27 | Reset pin |
| **DS3231 & OLED** | SDA / SCL | GPIO 21 / 22 | Default I2C bus |
| **DHT22** | DATA | GPIO 4 | 10kΩ pull-up to 3.3V if bare sensor |
| **LEDs** | Green / Yellow / Red | GPIO 32 / 33 / 25 | Use 220Ω current-limiting resistors |
| **Buzzer** | + | GPIO 26 | Active piezo buzzer |

### Required Arduino Libraries

- `MFRC522` (GithubCommunity)
- `ArduinoJson` (v7)
- `DHT sensor library` (Adafruit)
- `RTClib` (Adafruit)
- `Adafruit GFX Library` & `Adafruit SSD1306`

Before flashing, fill in `WIFI_SSID`, `WIFI_PASS`, `API_URL`, and your Supabase publishable key inside `firmware/agritrack_esp32.ino`.

## Roadmap

- [x] PostgreSQL schema, seed data, and `process_rfid_scan` RPC
- [x] Web dashboard with FEFO sorting and RFID scan simulator
- [x] Supabase Auth login screen & RLS policies
- [x] Draft ESP32 firmware sketch
- [ ] Physical ESP32 + RC522 wiring and field testing
- [ ] Device-specific API key check inside `process_rfid_scan`

## License

MIT License
