# Retro LED Clock

A beginner-friendly, Wi-Fi-connected 8×32 retro LED matrix clock built with an **ESP32-S3** and **MAX7219** display—designed for **zero soldering**, **1-click browser flashing**, and **single-screw-size (M3×10 mm) assembly**.

> **1-Click Browser Flasher &amp; Wiring Guide (No Coding / IDE Required):**  
> • **[Wiring &amp; Bench-Test Guide](WIRING.md)** *(or [web version](https://adamdbean.github.io/RetroClock/wiring.html))*  
> • **[1-Click USB Web Flasher](https://adamdbean.github.io/RetroClock/)** *(works in desktop Chrome, Edge, or WebSerial browsers)*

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

## Quick Start (`Wire → Flash → Test Display → Assemble`)

> **Tip:** Follow this exact order on your desk first! **You do NOT need to unplug the 5 display wires when putting the clock inside the 3D-printed case.**

### Step 1: Wire the Display (5 Wires, Zero Soldering)
Plug 5 Female-to-Female Dupont wires into the **`IN`** end (NOT `OUT`) of the MAX7219 matrix, matching the printed numbers right next to your ESP32-S3 pins:

| MAX7219 (`IN` side) | ESP32-S3 Pin |
| :--- | :--- |
| `VCC` | `3V3` *(or `5V`)* |
| `GND` | `GND` |
| `DIN` | `4` (`GPIO4`) |
| `CS` | `5` (`GPIO5`) |
| `CLK` | `6` (`GPIO6`) |

See **[WIRING.md](WIRING.md)** for full beginner photos/notes, optional touch pads (`GPIO7` / `GPIO12`), and troubleshooting.

### Step 2: Flash in Your Browser
1. Plug your ESP32-S3 into your computer using a **data-capable USB-C cable** *(try the second USB-C port if `USB` vs `UART` doesn't show up)*.
2. Open **[https://adamdbean.github.io/RetroClock/](https://adamdbean.github.io/RetroClock/)**.
3. If flashing doesn't connect right away, **hold `BOOT` → tap `RST` → release `BOOT`** (onboard LED turns **solid yellow**).
4. Click **Install Retro Clock Firmware**:
   * **First time on a fresh board:** check **Erase device**.
   * **Upgrading while keeping Wi-Fi:** leave **Erase device unchecked**.

### Step 3: Test Display &amp; Wi-Fi on Your Desk
1. Tap **`RST`** once — within ~10 seconds the LEDs should scroll **`RetroClock-XXXX  192.168.4.1`**.
2. Join Wi-Fi **`RetroClock-XXXX`** (password: `clock-setup`), open **`http://192.168.4.1`**, and save your home Wi-Fi &amp; timezone.
3. Wait for it to scroll its address (`http://retroclock.local` and IP), open it (`http://`, not `https://`), and confirm the clock reads cleanly.

### Step 4: Gather / Print &amp; Assemble (Wires Stay Connected!)
* **Print time &amp; filament:** **2 plates**, ~**200 g total PLA**, ~**6h 30m** total print time (Plate 1: outer shell; Plate 2: legs &amp; internal mounts—no AMS required!).
* **Gel cutting:** Print **[Gel_Cutting_Template_R1m.pdf](hardware/Gel_Cutting_Template_R1m.pdf)** (2 oval outlines per page) at **100% / Actual Size**, tape your smoked gel to the **back** of the paper, and cut along the **printed side**.
* Leave all 5 wires plugged in and mount the display + ESP32-S3 inside the shell. See **[BOM.md](BOM.md)** and **[hardware/README.md](hardware/README.md)**.

---

## Want to Customize or Add Features?
* See **[MODDING_WITH_AI.md](MODDING_WITH_AI.md)** for how to generate custom animations with free ChatGPT/Gemini/Claude, or fork this repo and compile custom `.bin` files for free in the cloud with GitHub Actions!

## Developer / Local Build
```bash
cd firmware
python3 tools/build_identity.py
pio run -e retro_clock
```
