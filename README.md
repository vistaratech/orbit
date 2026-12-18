<p align="center">
  <img src="./logo.png" alt="Orbit — KuttyBot Logo" width="180" />
</p>

<h1 align="center">Orbit — 3D Pan & Tilt Controller (KuttyBot)</h1>

An interactive **3D WebGL + Web Serial / WebUSB** controller for an Arduino Uno 2-axis phone stand (**KuttyBot**), built as a single-page installable **PWA** for desktop and mobile.

Drag the live 3D stand model, steer with a 2D thumb joystick, trigger expressive bot reactions with blinking 3D eyes, or let it follow motion and react to sound — all synced in real time with your Arduino Uno servos.

![KuttyBot 3D-printed pan and tilt stand diagram](./image.png)

---

## Features

### Real-Time 3D & Servo Control
- **Interactive 3D KuttyBot Model (WebGL):** Custom zero-dependency 3D model showing the round base, rotating hub, orange neck & U-bracket, blue SG90 tilt servo, beige fins, open phone pocket, and animated blinking eyes.
- **Steer Directly in 3D:** Drag the 3D stand in **Steer** mode to move both servos live, or switch to **Orbit** (or right-drag / `Shift+drag` + scroll wheel) and use **`3/4`**, **`Front`**, **`Side`**, and **`Back`** camera presets.
- **Zero-Lag Serial Streaming:** Uses leading-edge (`0 ms`) sending with `22 ms` latest-value coalescing over 9600-baud serial so the physical servos track smoothly while dragging without queue buildup.
- **2D Touch Joystick & Speed Modes:** Control Pan and Tilt together with one thumb, and switch between **Instant**, **Smooth** (`360 ms`), and **Cinematic** (`850 ms`) transitions.
- **Keyboard Shortcuts (Desktop):** `Arrow Keys` / `WASD` (`±5°`), `Space` (center both), and `1`–`4` (quick reactions).

### Automatic Reactions & Smart Modes
- **6 Expressive Bot Reactions:** `Nod Yes`, `Shake No`, `Curious`, `Look Around`, `Happy`, and `Sleep` — complete with matching 3D eye expressions (`happy`, `curious`, `alert`, `sleep`).
- **Auto Alive (Idle Mode):** Gently glances around and blinks naturally when idle.
- **Auto Patrol (Sweep):** Continuous smooth sweeping motion across the room.
- **Saved Angle Presets:** Built-in `Center`, `Desk`, `High`, `Left`, and `Right` positions plus custom presets saved in `localStorage`.
- **Sound / Clap Reaction:** Uses the browser microphone (`getUserMedia`) to perk up and react when you clap or speak nearby.
- **Camera Motion Follow:** Uses the device webcam to detect movement and smoothly steer Pan & Tilt toward motion.

### Mobile-Ready & Installable PWA
- Responsive mobile portrait layout puts the **3D preview at the top** with tabbed touch controls (**Controls**, **Reactions**, **Presets & AI**) underneath.
- Installable as a standalone app on desktop and mobile (`manifest.webmanifest` + offline `sw.js`).
- **Desktop USB:** Uses **Web Serial API** in Chrome / Edge.
- **Android USB OTG:** Includes a built-in **WebUSB** serial bridge supporting official Arduino Uno (`CDC-ACM`), `CH340`, `CP2102`, and `FTDI` adapters.

---

## Hardware & Wiring

### Components
- **Arduino Uno** (or compatible ATmega328P board)
- **2× Micro Servos** (e.g., SG90 / MG90S)
- **3D-Printed KuttyBot Stand** (~86 g total filament across 4 parts: Base `28 g`, Neck `26 g`, Pocket `25 g`, Hub `7 g`)
- USB cable (plus USB OTG adapter if connecting to an Android phone)

### Pin Connections
| Axis | Servo | Arduino Uno Pin | Mechanical Range | Center |
| :--- | :--- | :--- | :--- | :--- |
| **Pan** (Left / Right) | Servo 1 | **`D5`** | `0°` – `180°` | `90°` |
| **Tilt** (Down / Up) | Servo 2 | **`D2`** | `60°` (Down) – `120°` (Up) | `90°` |

> **Power tip:** Connect servo `VCC` (`+5V`) and `GND` properly. If your servos jitter or reset the Uno under load, power the servos from an external `5V` supply and share a common `GND` with the Uno.

> **Tilt orientation note:** The firmware accepts `TILT <60-120>`. Because the KuttyBot tilt horn is mounted behind the phone pocket, the web UI maps `60° · DOWN` → `TILT 120` and `120° · UP` → `TILT 60` (`180 - angle`) so `60°` tilts downward and `120°` tilts upward.

---

## Quick Start

### 1. Upload Firmware to Arduino Uno
1. Open [uno_pan_tilt_firmware/uno_pan_tilt_firmware.ino](./uno_pan_tilt_firmware/uno_pan_tilt_firmware.ino) in **Arduino IDE**.
2. Select **Board:** `Arduino Uno` and your **Port**.
3. Click **Upload** (uses the built-in Arduino `Servo.h` library, `9600` baud).

### 2. Run the Web App Locally
Web Serial, WebUSB, Camera, Microphone, and PWA installation require a **secure context** (`localhost` or `HTTPS`):

```bash
# Using Python
python -m http.server 8000

# Or using Node.js
npx serve .
```

Then open `http://localhost:8000` in **Google Chrome** or **Microsoft Edge**, click **Connect Uno**, and select your board.

### 3. Deploy to Vercel
This project is a zero-build static site with PWA headers preconfigured in [vercel.json](./vercel.json):
1. Import `https://github.com/vistaratech/orbit` into **Vercel**.
2. Keep **Framework Preset** as `Other`, **Build Command** empty, and **Output Directory** as `.`.
3. Deploy — Vercel serves it over HTTPS automatically.

---

## Serial Command Reference (`9600` baud)

You can also test the Arduino directly from the Arduino IDE Serial Monitor (line ending: **Newline** `\n`):

| Command | Description | Response |
| :--- | :--- | :--- |
| `PAN <0-180>` | Smoothly move Pan servo on `D5` (supports decimals) | `OK PAN <angle>` |
| `TILT <60-120>` | Smoothly move Tilt servo on `D2` (supports decimals) | `OK TILT <angle>` |
| `M <pan> <tilt>` | Smoothly move both axes together (`0-180`, `60-120`) | `OK M <pan> <tilt>` |
| `SPEED <20-400>` | Set max slew speed in degrees/sec (default `220`) | `OK SPEED <deg/s>` |
| `CENTER` | Smoothly move both servos to `90°` | `OK CENTER` |
| `HELP` | Print supported commands | `Commands: PAN <0-180>, TILT <60-120>, M <pan> <tilt>, SPEED <20-400>, CENTER, HELP` |

---

## Project Structure

```text
orbit/
├── index.html                           # Self-contained UI, WebGL 3D model, reactions, Web Serial & WebUSB
├── uno_pan_tilt_firmware/
│   └── uno_pan_tilt_firmware.ino        # Arduino Uno serial parser & Servo controller (D5 Pan, D2 Tilt)
├── manifest.webmanifest                 # PWA install manifest
├── sw.js                                # Network-first Service Worker for offline PWA support
├── logo.png                             # High-res Orbit KuttyBot emblem
├── icon.svg                             # Vector app icon
├── icon-192.png                         # PWA icon (192x192)
├── icon-512.png                         # PWA / Apple touch icon (512x512)
├── vercel.json                          # Cache & MIME headers for Vercel static deployment
├── image.png                            # KuttyBot 3D stand assembly & filament diagram
└── .gitignore
```

---

## Browser Compatibility
- **Desktop (Windows / macOS / Linux):** Google Chrome or Microsoft Edge via **Web Serial API** over `localhost` or `HTTPS`.
- **Android:** Google Chrome via **WebUSB** + USB OTG cable (`HTTPS`).
- **iOS Safari:** Web Serial / WebUSB are not supported by iOS browsers; the 3D preview, reactions, presets, and UI still work offline in preview mode.
