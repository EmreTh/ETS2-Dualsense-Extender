# ETS2 DualSense Extender

![Version](https://img.shields.io/badge/Release-v2.0.1-00D2FF?style=flat-square)
![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011%20(x64)-0078D4?style=flat-square)
![Controller](https://img.shields.io/badge/Controller-PS5%20DualSense-003791?style=flat-square)
![Game](https://img.shields.io/badge/Game-ETS2%20%2F%20ATS-25CE8B?style=flat-square)
![Languages](https://img.shields.io/badge/UI%20Languages-7%20(EN%20TR%20DE%20FR%20ES%20RU%20ZH)-00D2FF?style=flat-square)
[![VirusTotal](https://img.shields.io/badge/VirusTotal-Microsoft%20%26%20Google%20Clean-25CE8B?style=flat-square)](https://www.virustotal.com/gui/file/c5c52c96fa5a1bd8626c581d5101bef8846d0e9968ff3a480e4c7de9e76530cc)
![License](https://img.shields.io/badge/License-PolyForm%20Noncommercial%201.0.0-F5AD34?style=flat-square)

**ETS2 DualSense Extender** is a lightweight, real-time **Telemetry, Adaptive Trigger, 4-Channel VCM Audio-Haptic, RGB Lightbar & 2-Layer Control Preset** companion for **Euro Truck Simulator 2** (and **American Truck Simulator**) using a **PlayStation 5 DualSense** controller on Windows.

➡️ **[Download Latest Release (v2.0.1 Win64)](https://github.com/EmreTh/ETS2-Dualsense-Extender/releases/latest)**

> **Recommended Connection:** For the **best experience** — including full **4-Channel VCM HD Audio Haptics** alongside lowest-latency adaptive triggers and LEDs — connect your DualSense controller **directly via a USB-C cable**.  
> **Wireless Support:** If you prefer playing **wirelessly**, this project also supports the **DS5 Bridge** (Raspberry Pi Pico 2) project, automatically falling back to tuned **Smart HID** haptics over wireless.

> [!IMPORTANT]
> **FIRST-TIME SETUP REQUIRED — Configure Game Files via the `ETS2 Setup` Tab Before Playing!**  
> Before launching Euro Truck Simulator 2 for the first time, **close ETS2**, open **`ETS2_DualSense_Extender.exe`**, navigate to the **`ETS2 Setup`** tab, and configure your game files there first (install the **Telemetry Plugin `scs-telemetry.dll`** and apply the **DualSense Preset** to your ETS2 profile).  
> Without running **ETS2 Setup** first, telemetry haptics, adaptive triggers, and `R1`/`L1` shortcuts will not be active in-game. Automatic `.orig_bak` and `.prev_bak` backups of your original files are always created so you can revert with one click.

> [!WARNING]
> **IMPORTANT — ETS2 Cannot Recognize DualSense Button Icons Natively!**  
> When Steam Input is disabled (required for native DualSense adaptive triggers & haptics), Euro Truck Simulator 2 reads the DualSense through legacy **DirectInput (`di8`)** and displays confusing generic labels like **`Button 1`**, **`Button 2`**, **`Button 3`** instead of PlayStation symbols (`✕`, `○`, `□`, `△`, `L1`, `R1`).  
> **Do NOT use ETS2's in-game Controls screen to learn the bindings!** Open the **Shortcuts** tab inside **ETS2 DualSense Extender** instead — it includes an **interactive visual DualSense controller diagram** with **Normal**, **`L1` Held**, **`R1` Shifter**, and **Menu Controls** tabs so you can see every button and shortcut at a glance.

Includes an event-driven DirectX 11 Hub UI (~0% idle GPU usage) localized into **7 languages** (**English, Türkçe, Deutsch, Français, Español, Русский, 简体中文**).

---

## Screenshots

### Interactive DualSense Shortcuts Diagram (`Shortcuts` Tab)
Switch between **Normal (Layer 1)**, **Hold L1 (Layer 2)**, **Hold R1 (Shifter)**, and **Menu Controls** — hover any label to highlight the exact button on the controller:

![Interactive DualSense Shortcuts Diagram](docs/images/05-shortcuts-diagram.jpg)

### Hub Control Panels

| Triggers & Pedals (`L2` / `R2`) | Shifter & Engine |
| :---: | :---: |
| ![Triggers & Pedals](docs/images/01-triggers-pedals.png) | ![Shifter & Engine](docs/images/02-shifter-engine.png) |

| Road, Cabin & 4Ch VCM Audio | LEDs & Alerts |
| :---: | :---: |
| ![Road, Cabin & Audio](docs/images/03-road-cabin-audio.png) | ![LEDs & Alerts](docs/images/04-leds-alerts.png) |

---

## Quick Start (End Users)

1. **Download & Extract:** Download `ETS2_DualSense_Extender_v2.0.1.zip` from **[Releases](https://github.com/EmreTh/ETS2-Dualsense-Extender/releases/latest)** and extract `ETS2_DualSense_Extender.exe`, `ds5w_x64.dll`, and `scs-telemetry.dll` into the same folder.
2. **Disable Steam Input:** In Steam, right-click *Euro Truck Simulator 2* -> **Properties -> Controller -> Disable Steam Input** so ETS2 uses DirectInput cleanly and does not conflict with DualSense adaptive triggers.
3. **Run First-Time Setup (`ETS2 Setup` Tab) — Required Before Launching the Game:**
   - Make sure **ETS2 is closed**.
   - Launch `ETS2_DualSense_Extender.exe` *(if Windows SmartScreen appears, click **More info → Run anyway**)* and open the **`ETS2 Setup`** tab.
   - Verify your ETS2 install path and click **Install Telemetry Plugin (`scs-telemetry.dll`)**.
   - Select your ETS2 profile and click **Apply DualSense Preset** *(or **Apply Preset to ALL Profiles**)*.
   - Your original files are permanently backed up as `config.cfg.orig_bak` / `controls.sii.orig_bak`, and a rolling snapshot is saved to `.prev_bak`. You can revert anytime with one click.
4. **Drive:** Launch ETS2 (keep `ETS2_DualSense_Extender.exe` open or minimized to tray), press **`L1 + O`** to fire up the engine, and drive!

### First-Run SmartScreen Notice
> [!TIP]
> **Windows SmartScreen ("Windows protected your PC"):**  
> Because this is a free, open-source project without a paid commercial code-signing certificate, Windows SmartScreen may display an *"Unknown publisher"* popup the first time you launch `ETS2_DualSense_Extender.exe`.  
> This is normal for unsigned open-source Windows apps — click **More info** → **Run anyway** to launch it. If you want to verify the file first, check the [live VirusTotal scan and SHA-256 checksums](#security-transparency--virustotal-v201) below.

### In-Game DirectInput Button Labels
> [!NOTE]
> **Why do ETS2's Options show "Button 1 / Button 2"?**  
> ETS2's DirectInput driver has no built-in PlayStation DualSense icon mapping when Steam Input is disabled. This is normal and does **not** affect any feature — simply use the **visual DualSense diagram in the app's Shortcuts tab** to view every normal, `L1`, `R1`, and menu binding clearly.

---

## Key Features

### Adaptive Triggers (`L2` / `R2`) & Hardware Protection
- **Air-Pressure & Speed-Scaled Braking (`L2`):** Dynamic pedal stiffness with rest-safe start zone, 48 ms release MCU flush, 15 Hz ABS wheel-lock pulsation, engine-off / dead-pedal resistance, and sustained thermal brake fade (`>= 196°C` for `> 2.5s`, softening to `>= 40%` while preserving ABS).
- **Progressive Throttle (`R2`):** Speed- and torque-scaled accelerator resistance, 550 RPM hill-climb lugging feedback (15 Hz), 55 Hz drive-wheel traction-loss warning, and **Cruise Control Free Trigger** (relaxes `R2` while cruise holds speed, restoring smoothly on manual overtake).
- **Optional Two-Stage Progressive Pedals (`0x21` 10-Zone Feedback):** Native DualSense multi-zone curve with adjustable split point (`20%–90%`) and 2nd-stage stiffness (`0%–100%`, zero mechanical clicks).
- **Sequential Clutch Shifting (`R1 + R2 / L2`):** Holding `R1` cuts throttle/brake in ETS2 and converts `R2`/`L2` into tactile mechanical shift paddles with configurable `1 / 2 / 3`-gear micro-taps, optional `R1 + L1` single-step (`±1`) override, two-stage *ka-thunk* body jolt, and missed-gear grinding feedback.
- **Hardware Safety Guardrails:** All trigger and body forces are capped below maximum stall torque (`<= 82–86%`), stationary idle auto-sleep relaxes trigger motors after 25s untouched, and crash/exit hooks always reset the controller to neutral.

### Realistic Engine, Chassis & Cabin Haptics
- **Manual Ignition & Starter Sequence (`L1 + O`):** The profile configurator disables throttle auto-start (`g_engine_start_auto "0"`), so pressing `R2` won't accidentally start the truck. Starting via **`L1 + O`** delivers subtle cranking pulses -> unmistakable single diesel catch thump -> calm idle and torque-scaled running engine feedback.
- **Road, Chassis & Cabin Physics:** 16-wheel speed-coupled grass/gravel/rumble-strip textures, filtered bridge expansion joints & potholes, fifth-wheel trailer attach & detach lock pulses, directional left/right turn-signal & hazard relay clicks, parking brake lock/air-release + stall judder, refueling liquid resonance + nozzle shutoff click, and single-shot collision impacts (muted automatically while tipped over to prevent repeated ground-scrape ticking).
- **Process-Isolated WASAPI Audio-Haptic Sync:** Captures only `eurotrucks2.exe` / `amtrucks.exe` game audio (ignoring Spotify, Discord, YouTube, etc.) and supports **4-Channel USB Audio VCM** (Channels 3–4 raw stream) with seamless **Smart HID** fallback.

### Smooth Animated Mirror Glances, Unconditional `R3` Zoom & 2-Layer `L1` Controls
- **Animated Interior Head-Turn (`L1 + Right Stick`):** Crisp, smooth cabin head rotation to the **Right Mirror** (`L1 + Right`) and **Left / Look Back** (`L1 + Left`) with smooth return to exact center on release — no jarring instant camera teleports.
- **Always-On `R3` Camera Zoom:** `R3` zooms anytime — both during normal free-look and while holding `L1` to inspect mirrors.
- **Native ETS2 Menu Navigation:** Leaves `X` (Select) and `O` (Back) to ETS2's native `ui_joy` handler so menus register clean single clicks with zero double-clicking.

### RGB Lightbar, Color Studio & 7-Language Hub UI
- **Color Studio Tab:** Full RGB/Hex (`#RRGGBB`) customization for all 14 lighting roles (4 RPM bands, blinkers, speed-limit double flash, Blue–Red police fine strobe, sleep breathing, Aqua refueling wave, tollgate, ferry/train, job delivery & cancellation) plus per-color and global reset.
- **5-LED Fuel Gauge & Mic Warning LED:** Displays remaining fuel across the 5 touchpad LEDs and lights/blinks the orange Mic LED on critical engine, oil, air, or coolant warnings.
- **7-Tab Midnight Studio UI:** Includes a dedicated interactive **Shortcuts** tab, instant switching between **English, Türkçe, Deutsch, Français, Español, Русский, and 简体中文**, System Tray minimization, and ~0% idle GPU usage.

---

## Controller Layout & Shortcuts

> [!IMPORTANT]
> Because ETS2 cannot natively recognize DualSense PlayStation button symbols over DirectInput (it shows generic `Button 1 / Button 2 / ...`), always refer to the **visual DualSense controller map** inside the app's **Shortcuts** tab — you can switch between **Normal**, **`L1` Held**, **`R1` Shifter**, and **Menu Controls** views in all 7 languages!

### Driving, Clutch & Shifter
| Input | Action |
|---|---|
| **Left Stick** | Steering |
| **R2 / L2** | Progressive Throttle / Brake |
| **R1 (Hold)** | Clutch & Shift Mode *(cuts pedals, arms trigger break walls)* |
| **R1 + R2** | Shift Up *(1 / 2 / 3 gears per pull)* |
| **R1 + L2** | Shift Down *(stops cleanly at `N`, never overshoots into `R`)* |
| **R1 + L1 + R2 / L2** | Temporary Single-Step Shift (`±1`, when enabled) |

### Camera, Animated Mirrors & Zoom
| Input | Action |
|---|---|
| **Right Stick** | Free Interior Look *(without `L1`)* |
| **R3** | **Camera Zoom** *(always active, including while holding `L1` on mirrors)* |
| **L1 + Right Stick → (Hold)** | Smooth Animated **Right Mirror** Glance *(smoothly returns to center)* |
| **L1 + Right Stick ← (Hold)** | Smooth Animated **Left / Look Back** *(smoothly returns to center)* |
| **L1 + Right Stick ↑ / ↓** | Next / Previous Camera (`1–8`) |

### 2-Layer `L1` Bindings (Normal vs. Hold `L1`)
| Button | Layer 1 (Normal) | Layer 2 (`L1` Held) |
|---|---|---|
| **X (Cross)** | Parking Brake (`Space`) | Attach / Detach Trailer (`T`) |
| **O (Circle)** | Activate / Confirm (`Enter`) | **Engine Start / Stop (`E`)** |
| **Square** | Horn (`H`) | Air Horn (`N`) |
| **Triangle** | Light Horn / Flash (`J`) | High Beams (`K`) |
| **D-Pad Left** | Left Turn Signal | Cruise Control Speed `-` |
| **D-Pad Right** | Right Turn Signal | Cruise Control Speed `+` |
| **D-Pad Up** | Hazard Lights (`F`) | Cruise Control On / Off (`C`) |
| **D-Pad Down** | Light Modes (`L`) | Warning Beacons (`O`) |
| **L3** | Wipers (`P`) | Cruise Control Resume |
| **R3** | Camera Zoom | Camera Zoom *(Always Active)* |
| **Options** | Pause Menu (`Esc`) | Advisor / Pause (`F1`) |
| **Touchpad** | World Map (`M`) | Dashboard Info (`I`) |
| **Create / Share** | Route Advisor / HUD (`F3`) | Screenshot (`F10`) |

### ETS2 Menu Navigation
- **X (Cross):** Select / Confirm *(handled natively by ETS2 `ui_joy` — single click)*
- **O (Circle):** Back / Cancel *(handled natively by ETS2 `ui_joy`)*
- **Left Stick:** Move Menu Cursor

---

## Connection Modes (Wired USB-C & Wireless DS5 Bridge)

| Mode | Experience | Notes |
|---|---|---|
| **USB-C Cable *(Best / Recommended)*** | Full **4-Channel VCM HD Audio Haptics** + Adaptive Triggers + RGB Lightbar | Delivers the richest diesel engine, road surface, and cabin haptic fidelity via direct DualSense USB audio channels 3–4 (with automatic HID fallback if audio is unavailable). |
| **Wireless via `DS5 Bridge`** | **Smart HID** Haptics + Adaptive Triggers + RGB Lightbar | Want a wireless setup? This project fully supports the **DS5 Bridge** (Raspberry Pi Pico 2) wireless dongle project and automatically switches to Smart HID output without needing manual reconfiguration. |

---

## Security, Transparency & VirusTotal (`v2.0.1`)

- **Open-Source & CI-Built:** Release binaries are compiled directly from this public repository on GitHub's official `windows-latest` runners using **Microsoft Visual Studio (MSVC x64)** with **zero network DLLs** (`ws2_32` / `wininet` / `winhttp` are never linked) and **zero cryptography/shell-exec imports**.
- **VirusTotal Scan (`ETS2_DualSense_Extender.exe`):** **[View Live VirusTotal Report](https://www.virustotal.com/gui/file/c5c52c96fa5a1bd8626c581d5101bef8846d0e9968ff3a480e4c7de9e76530cc)**
  - **Microsoft Defender, Google Safe Browsing, Kaspersky, Bitdefender, ESET, Malwarebytes, Avast, Sophos, CrowdStrike** — all **Clean / Undetected**.
  - Because this is a free open-source hobby project without a paid commercial Authenticode certificate, 2–3 generic machine-learning scanners (such as `Bkav Pro`, `SecureAge`, `Symantec ML.Attribute`) may still flag unsigned executables. You can inspect all source code or build from source in 2 commands below.

### Verified Release Checksums (`v2.0.1`)
| File | SHA-256 |
| :--- | :--- |
| `ETS2_DualSense_Extender.exe` | `C5C52C96FA5A1BD8626C581D5101BEF8846D0E9968FF3A480E4C7DE9E76530CC` |
| `ds5w_x64.dll` | `D859F6FB95B85EECED1FE25AD5B8488F74790F41188D5CCD5CE8512101FD8588` |
| `scs-telemetry.dll` *(Official RenCloud v1.12.1)* | `1D03DBC7A975E72203C60A7B9998021CEB8800B836BF28A131279979AD386CD4` |

---

## Build from Source (Windows x64)

### Requirements
- Windows 10 / 11 (64-bit)
- **Visual Studio 2022 (MSVC x64)** *(recommended, used by GitHub Actions)* **or** MSYS2 **UCRT64** (`mingw-w64-ucrt-x86_64-gcc`, `cmake`, `ninja`)

### Build & Run Unit Tests
```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\bin\ETS2_DualSense_Tests.exe
```

---

## Disclaimer & Limitation of Liability

**IMPORTANT — PLEASE READ CAREFULLY BEFORE USING THIS SOFTWARE:**

1. **Provided "AS IS" Without Warranty:** This software, its source code, compiled binaries, and profile configuration utilities are provided **"AS IS"**, without warranty of any kind, express or implied, including but not limited to warranties of merchantability, fitness for a particular purpose, reliability, or non-infringement.
2. **Use Strictly at Your Own Risk:** By downloading, building, installing, or running this software, you assume full responsibility and all risks associated with its use. Under no circumstances shall the author or contributors be held liable for any direct, indirect, incidental, special, exemplary, or consequential damages — including, without limitation:
   - Hardware wear, actuator fatigue, thermal issues, or damage to any controller (such as DualSense adaptive trigger gears or voice-coil motors), USB port, audio interface, or PC hardware;
   - Operating system instability, crashes, data loss, or corrupted/modified game configuration or save files (`config.cfg`, `controls.sii`, etc.);
   - Game crashes, multiplayer/convoy incompatibility, or account penalties in third-party games or online services.
3. **Backups & Safe Usage:** Although the configurator automatically creates `.orig_bak` and `.prev_bak` backups and enforces trigger force safety caps, you are solely responsible for maintaining your own backups and configuring haptic intensities safely for your hardware.
4. **No Affiliation / Trademarks:** This is an independent, unofficial fan project and is **not** affiliated with, endorsed by, sponsored by, or officially connected to **SCS Software s.r.o.** or **Sony Interactive Entertainment Inc.** *Euro Truck Simulator 2* and *American Truck Simulator* are trademarks of SCS Software s.r.o. *PlayStation* and *DualSense* are trademarks or registered trademarks of Sony Interactive Entertainment Inc.

---

## License & Commercial Use Policy

This project is licensed under the **[PolyForm Noncommercial License 1.0.0](LICENSE)** (`SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0`).

- **Permitted:** Free personal, hobby, private entertainment, educational, and non-commercial use, study, modification, and non-commercial redistribution (preserving the license and `Required Notice:` lines).
- **Prohibited:** Any commercial use, commercial redistribution, resale, bundling into commercial products/services, or monetization without prior written permission / a separate commercial license from the author.
- **Author Rights:** The author retains full copyright over the original project code and reserves the right to accept voluntary community donations or offer alternative licensing terms in the future.

For open-source third-party libraries bundled or linked by this project, see [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt).
