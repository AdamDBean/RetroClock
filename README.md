# Retro LED Clock

A beginner-friendly, Wi-Fi-connected 8×32 retro LED matrix clock built with an **ESP32-S3** and **MAX7219** display—designed for **zero soldering**, **1-click browser flashing**, and **single-screw-size (M3×10 mm) assembly**.

> **1-Click Browser Flasher (No Coding / IDE Required):**  
> Open **[https://adamdbean.github.io/RetroClock/](https://adamdbean.github.io/RetroClock/)** in desktop Chrome or Edge *(once GitHub Pages is enabled in Repo Settings → Pages → `main` / `/docs`)*.

---

## Features
* **No-Code Web Dashboard:** Retro-styled Web UI (`http://retroclock.local` or your clock's IP) with theme switcher, live clock readout, and mobile-friendly controls.
* **Scrolling Messages & Weekday Reminders:** Full-message smooth scrolling with configurable clock pause intervals.
* **Custom Countdowns:** Built-in countdowns (Halloween, Christmas, birthdays, etc.) with an excited day-of message.
* **Solar / Time Brightness Scheduler:** Automatically dim at sunset (with configurable offsets) and brighten at sunrise, plus optional brightness boost during reminders.
* **8×32 Pixel Animations (`RETROANIM/1`):** 16 LittleFS animation slots with a built-in browser pixel previewer.
* **Multi-Clock Sync & Home Assistant Ready:** Discover and control multiple clocks on your Wi-Fi, plus REST endpoints for Home Assistant.
* **Over-The-Air (OTA) Updates:** Upload future `.bin` updates straight from the clock's Web UI—no USB cable needed after initial flash.
* **Optional Tinfoil Capacitive Touch (`GPIO7`) & TempSpike Smoker Mode:** Hidden foil pad mod for touch interaction, plus optional NimBLE ThermoPro TempSpike cook ticker.

---

## Quick Start (3 Steps)

### Step 1: Gather Parts & Print the Case
* **Print time & filament:** **2 plates**, ~**200 g total PLA**, ~**6h 30m** total print time (Plate 1: outer shell; Plate 2: legs & internal mounts—no AMS required!).
* See **[BOM.md](BOM.md)** for the full Amazon parts list, search fallbacks, and per-clock cost breakdown (~**\$17–\$20 per clock**).
* See **[hardware/README.md](hardware/README.md)** for 3D-printed enclosure files and assembly notes.

### Step 2: Wire It Up (5 Wires, Zero Soldering)
Plug the **included Female-to-Female Dupont wires** from the **`IN`** side of the MAX7219 8×32 matrix to your ESP32-S3:

| MAX7219 (`IN` side) | ESP32-S3 Pin |
| :--- | :--- |
| `VCC` | `3V3` *(or `5V`/`VIN` if using 5V supply)* |
| `GND` | `GND` |
| `DIN` | `GPIO4` |
| `CS` | `GPIO5` |
| `CLK` | `GPIO6` |

*(Optional Touch Mod: Tape a small strip of aluminum/copper foil to the inside front-top of the case and run 1 wire to `GPIO7`.)*

### Step 3: Flash in Your Browser & Connect Wi-Fi
1. Plug your ESP32-S3 into your computer using a **data-capable USB-C cable**.
2. Open **[https://adamdbean.github.io/RetroClock/](https://adamdbean.github.io/RetroClock/)** in **Chrome** or **Edge** and click **Install Retro Clock Firmware**.
   * *Note:* Many ESP32-S3 boards have two USB-C ports (`USB` and `UART`). If no port appears, try the other port, or hold `BOOT`, tap `RST`, and release `BOOT`.
3. Once flashed, power the clock and join its setup Wi-Fi network **`RetroClock-XXXX`** (password: `clock-setup`).
4. Open **`http://192.168.4.1`**, enter your home Wi-Fi & timezone, and save.
5. After connecting, the clock scrolls its web address (e.g., `http://retroclock.local` and its IP) across the LED display. *(Make sure to bookmark `http://...`, not `https://`!)*

---

## Want to Customize or Add Features?
* See **[MODDING_WITH_AI.md](MODDING_WITH_AI.md)** for how to generate custom animations with free ChatGPT/Gemini/Claude, or fork this repo and compile custom `.bin` files for free in the cloud with GitHub Actions!

## Developer / Local Build
```bash
cd firmware
python3 tools/build_identity.py
pio run -e retro_clock
```
