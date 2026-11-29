# Retro clocks in Home Assistant

Installed and tested on both clocks on2026-10-19. Open
[Settings → Automations & scenes → Scripts](http://homeassistant.local:8123/config/script/dashboard)
and search **Retro Clocks**. Open the script’s three-dot menu → **More info**
to get its fields and Run button. This form was checked in the live HA browser.
You can also use Developer Tools → Actions or select the script action in an
automation. Use the fields rather than editing script code.

| Script suffix (`script.retro_clock_…`) | Fields / purpose |
|---|---|
| `send_message` | `message`, `mode: text` or `cycle`, `duration` seconds, `interval` ms, `speed`, `target` |
| `play_animation` | `animation_id: "01"`–`"16"`, `target` |
| `return_to_time` | `target`; ends message/animation/current reminder test |
| `set_brightness` | `brightness: 0`–`15`, `target` |
| `display_power` | `on: true` or `false`, `target` |
| `sync_time` | `target`; requests NTP |
| `test_tv_off` | Ten-second TV OFF/time test on both, automatically returns to time |

Use `target: all` for both. `local` is Prototype3 (the current HA gateway), not
whichever room you are in. Exact saved names, MACs and comma-separated MAC lists
also work. Unknown/ambiguous targets are rejected before any command is sent.
The user has not confirmed which MAC belongs to each room.

```yaml
action: script.retro_clock_send_message
data:
  target: all
  message: TV OFF
  mode: cycle
  duration: 600
  interval: 1000
```

Return with `script.retro_clock_return_to_time` and `target: all`. For brightness
use `script.retro_clock_set_brightness`, `brightness: 8`, `target: all`. Brightness0
is dimmest, not off. A brightness call updates the current day/night level when
the clock schedule is enabled. Display power keeps Wi-Fi running. Animations use
each clock's own saved numbered artwork; matching slot numbers need not match.

The local Mon–Fri06:50–07:00 TV OFF/time reminders already run on both clocks.
No duplicate HA schedule was installed. The optional weekday YAML is only an
alternative after deliberately disabling local reminders.

HA → Prototype3.136 → enrolled clocks uses trusted-LAN REST, no MQTT/cloud or
native auto-discovered HA entities. One selected clock offline causes a script
abort with partial results. In Traces, inspect the nested REST response and
`script_execution`; the outer service call can be HTTP200 even on an abort.
Successful two-device delivery reports200 and2/2; partial delivery207 and1/2.

The key and gateway URL are stored only in HA secrets. Never expose these pages
or API to the internet. Initial HA restart was owner-approved and completed;
there is no further restart required now. See the parent README for guarded
installation, private backup path and recovery. Exact tests and remaining OTA
limitation are in `../evidence/EVIDENCE.json`. Physical LED appearance remains an
owner check; HTTP/trace tests are runtime evidence.
