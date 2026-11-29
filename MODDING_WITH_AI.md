# Customizing & Modding with Free AI (ChatGPT / Gemini / Claude)

You don't need to be a programmer—or install VS Code—to customize your Retro Clock!

---

## 1. Zero-Code Customization (Animations & Smart Home)
90% of customizations don't require editing C++ firmware at all:
* **Custom 8×32 Pixel Animations:**
  1. Copy the contents of [`firmware/Animation_Format.md`](firmware/Animation_Format.md).
  2. Paste it into free ChatGPT, Gemini, or Claude and ask:
     > *"Using this `RETROANIM/1` format, create a 16-frame looping 8×32 animation of a rocket launching (or Pac-Man / coffee steam / bouncing ball)."*
  3. Paste the output straight into the **3. ANIMATIONS** tab in your clock's Web UI!
* **Webhooks & Home Assistant:**
  * Ask AI to write a Home Assistant automation or script that sends `POST` requests to `http://<clock-ip>/api/message` (great for weather alerts, 3D print completion tickers, or doorbell alerts). See [`firmware/Home_Assistant/README.md`](firmware/Home_Assistant/README.md).

---

## 2. Adding New Firmware Features (No Local IDE Needed!)
If you want to add new C++ behavior (like a sensor, buzzer alarm, or custom clock mode):

1. **Fork this repo** with a free GitHub account.
2. Click the **Actions** tab on your fork and click **"I understand my workflows, go ahead and enable them"** (one-time click).
3. **Only paste the 1–2 files you need** into free ChatGPT/Gemini/Claude instead of the whole repo:
   * **Pins:** `firmware/RetroClock/PinConfig.h`
   * **Clock / Routes / Loop:** `firmware/RetroClock/RetroClock.ino`
   * **Web Dashboard:** `firmware/RetroClock/WebUi.h`
4. **Use this starter prompt:**
   > *"This is an Arduino/PlatformIO ESP32-S3 (`esp32-s3-devkitc-1`) project using `MD_MAX72XX` (`DIN=4, CS=5, CLK=6`). Please add [YOUR FEATURE]. Give me exact search-and-replace edits without omitting code with `...`."*
5. Commit your edit right on **github.com**. GitHub Actions will compile it in the cloud for free in ~1 minute and give you a `retro-clock-ota-firmware` `.bin` download!
6. Upload that `.bin` in your clock's Web UI under **`07 Over-The-Air Firmware Update`**—no USB cable required!
