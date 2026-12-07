# RetroClock OS Modular Applet & Plugin Spec (v1)

## Hardware Profile (ESP32-S3-N16R8)
- **RAM + PSRAM:** 320 KB internal SRAM + **8 MB OPI PSRAM** enabled (`dio_opi` for bootloader-safe OTA over existing 8 MB flashes, `qio_opi` for fresh 16 MB USB flashes).
- **LittleFS Capacity:**
  - Existing 8 MB OTA partition table (`default_8MB.csv`): **1.5 MB LittleFS** (`/apps` + `/plugins`).
  - Fresh 16 MB USB flash (`[env:retro_clock_16mb_usb]`, `large_spiffs_16MB.csv`): **7.2 MB LittleFS** + dual 4.7 MB OTA slots.

---

## Tier 1: Pure Lua Applets (`/apps/<id>.lua`)
Single `.lua` file (`<= 6 KB`) with header metadata (`-- @name`, `-- @desc`, `-- @input`) and optional hooks (`onInit`, `onTick`, `onTrigger`, `onTap`, `onRender`, `onBleAdv`, `onMessage`).

## Tier 2: Packaged Plugin Folders (`/plugins/<id>/`)
Multi-file modules combining custom HTML/JS/CSS dashboards with optional background Lua hardware/network logic:

```text
/plugins/<id>/
  manifest.json   # required metadata & file list
  index.html      # web UI served at /plugin/<id>/index.html
  app.js          # optional helper script
  style.css       # optional stylesheet
/apps/<id>.lua    # optional background Lua backend (same Lua engine & APIs)
```

### `manifest.json` Schema
```json
{
  "id": "tempspike_smoker",
  "name": "TempSpike Smoker",
  "desc": "Live probe curves & target alarms",
  "version": "1.0.0",
  "entry": "index.html",
  "files": ["manifest.json", "index.html", "app.js"]
}
```
If `"files"` includes `"app.lua"` (or `hasLua: true`), ClockOS saves it to `/apps/<id>.lua` and loads it into `AppEngine`.

### GitHub Repository `catalog.json` Schema
```json
{
  "name": "RetroClock Official Add-Ons",
  "apps": [
    {
      "id": "steam_deal",
      "kind": "lua",
      "name": "Steam Price Watch",
      "desc": "Price drop watch & alert",
      "url": "https://raw.githubusercontent.com/<org>/<repo>/main/apps/steam_deal.lua"
    },
    {
      "id": "demo_dashboard",
      "kind": "plugin",
      "name": "Custom Dashboard Plugin",
      "desc": "Custom HTML/JS UI + Lua backend",
      "manifest": "https://raw.githubusercontent.com/<org>/<repo>/main/plugins/demo_dashboard/manifest.json"
    }
  ]
}
```

### ClockOS Tier-2 Plugin Bridge APIs
- **Serve static plugin assets:** `GET /plugin/<id>/<file>`
- **Plugin telemetry & state (no flash wear):** `app.pub(str)` in Lua -> `GET /api/plugins/state?id=<id>` returns JSON including `"pub"`, `"status"`, `"error"`, `"enabled"`, `"logs"`.
- **Browser -> Lua actions:** `POST /api/plugins/msg` (`id`, `payload`, `_token`) calls `onMessage(payload)` in Lua and returns updated state JSON.
- **Time-series chart history (PSRAM-backed ring buffers):**
  - Lua: `history.push(series, value)` (up to 240 points/series) & `history.clear(series)`
  - JS: `GET /api/plugins/history?id=<id>&series=<name>` -> `{"series":"...","points":[[ts_s, val], ...]}`
- **Shared clock control & Live View:** Plugins can read `/api/frame`, `/api/status`, and trigger Lua via `/api/plugins/msg`.
