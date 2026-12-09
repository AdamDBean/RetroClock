# Wiring & Bench-Test Guide (Zero Soldering)

**Recommended build order:**  
`1. Wire on your desk` → `2. Flash over USB` → `3. Test the display & Wi-Fi` → `4. Assemble the case`

> **Good news:** Once the 5 wires are plugged in and tested on your desk, **you do NOT need to unplug them to put the clock together.** The printed display carrier and controller mount are designed so the wired display and ESP32-S3 drop straight into the case together.

---

## Step 1: Wire the Display (5 Wires)

Use **5 Female-to-Female Dupont jumper wires** (usually included right in the box with the MAX7219 display).

### Check Which Side of the Display to Use!
Look closely at the **two short ends** of the green 4-in-1 MAX7219 LED board:
- One end is labeled **`IN`** (pins labeled `VCC`, `GND`, `DIN`, `CS`, `CLK`).
- The opposite end is labeled **`OUT`** (`DOUT`, etc.).
- **Plug ONLY into the `IN` side.** Nothing happens if you plug into `OUT` (it won't break anything, the LEDs just stay dark).

### Wire Map

Match the **printed text right next to the metal pins** on your ESP32-S3 (boards often just print `4`, `5`, `6` instead of `GPIO4`, `GPIO5`, `GPIO6`):

| Display (`IN` end) | ESP32-S3 Board Pin | Notes |
| :--- | :--- | :--- |
| **`VCC`** | **`3V3`** *(or `5V`)* | `3V3` works great with normal indoor brightness |
| **`GND`** | **`GND`** *(or `G`)* | Any `GND` pin on the board works |
| **`DIN`** | **`4`** *(GPIO 4)* | Data in |
| **`CS`** | **`5`** *(GPIO 5)* | Chip select |
| **`CLK`** | **`6`** *(GPIO 6)* | Clock |

```text
MAX7219 (IN side)                 ESP32-S3 (N16R8)
  [VCC]  ----------------------->   3V3 (or 5V)
  [GND]  ----------------------->   GND
  [DIN]  ----------------------->   4
  [CS]   ----------------------->   5
  [CLK]  ----------------------->   6
```

### Optional: Capacitive Touch Foil Mod (Add Later or Now)
If you want to tap the top of the clock to trigger applets, switch modes, or cycle brightness:
- Tape a small strip of aluminum or copper foil inside the front-top of the case and plug 1 jumper wire from the foil to **`7`** (`GPIO 7`).
- Optional second pad: plug a second foil strip to **`12`** (`GPIO 12`).

---

## Step 2: Flash the Firmware in Your Browser

1. Plug a **data-capable USB-C cable** between your computer and the ESP32-S3.
   - Many ESP32-S3 boards have **two** USB-C ports (`USB` and `UART`). Either can flash depending on your board—if one doesn't show a serial port, try the other.
2. Open **[https://adamdbean.github.io/RetroClock/](https://adamdbean.github.io/RetroClock/)** in a desktop browser that supports WebSerial (Chrome, Edge, or compatible browsers).
3. **Put the board in flash mode (recommended if flashing stalls or fails):**
   - Press and **hold** the **`BOOT`** button.
   - While holding `BOOT`, **tap and release** the **`RST`** (Reset) button.
   - **Release `BOOT`**. On many N16R8 boards, the onboard LED turns **solid yellow/amber**—that means it's waiting for firmware!
4. Enter a clock name, click **Install Retro Clock Firmware**, and choose your board's serial port.
5. **Erase option:**
   - **First time on a new board:** Check **Erase device** so factory test code is cleared and plugin storage formats cleanly.
   - **Updating an existing RetroClock:** Leave **Erase device** **unchecked** to keep your Wi-Fi & settings.
6. Wait for flashing to reach **100%**.

---

## Step 3: Test Display & Wi-Fi on Your Desk

1. Tap the **`RST`** button on the ESP32-S3 once (or unplug and replug USB-C).
2. Within **5–10 seconds**, the LED matrix should light up and scroll **`RetroClock-XXXX  192.168.4.1`**.
   - **Screen completely dark?** Double-check you plugged into **`IN`** (not `OUT`), verify `DIN=4`, `CS=5`, `CLK=6`, `VCC`, `GND`, and press `RST`.
3. Close the installer window, then click **Connect for Wi-Fi setup** on the installer page. Select the clock’s USB port. Scan for a 2.4 GHz network or type its name manually, enter its password, and click **Save and connect**.
4. Open the clock address shown and set your timezone. If USB setup is unavailable, join **`RetroClock-XXXX`** (password **`clock-setup`**) and open **`http://192.168.4.1`** to configure Wi-Fi instead.
5. Once connected to home Wi-Fi, the clock scrolls its address (e.g. `http://retroclock.local` and its IP). Open **`http://<clock-ip>`** (`http://`, not `https://`) in your browser:
   - Confirm the time appears cleanly and right-side-up (use the Web UI **Clock Face → Mirror / Flip / Rotation** toggles if needed).

---

## Step 4: Assemble Into the 3D-Printed Case

**Leave all 5 wires plugged in!** Because your wires stay attached to both the display and the ESP32-S3:
1. Mount the lighting gel sheet and LED matrix carrier into the front shell.
2. Gently tuck the 5 Dupont wires along the carrier wire slot and drop the ESP32-S3 into its cradle.
3. Slide the rear curved cover closed and fasten the **2 underside screws** (`M3 × 10 mm`).
4. Plug USB-C power into the back—you're done!

For full step-by-step mechanical screw details, see [hardware/README.md](hardware/README.md).
