# Retro Clock animation format — design draft

This defines the planned Animation box and trigger interface; animation playback is not in the current firmware.

The box will show a 32×8 sample display, a numbered gallery (IDs `01`–`16`), and an editor/import area. Selecting a number previews the sample; a separate **Play on** selector targets the living-room clock, basement clock, or both. Each clock will keep the same numbered animation library so triggers stay simple. A numeric ID is stable even if its display name changes.

## Plain text file

Use UTF-8/ASCII text with LF or CRLF line endings. `#` means a lit pixel and `.` means an unlit pixel. Every frame has exactly 8 rows of 32 characters.

```text
RETROANIM/1
ID 01
NAME HEART PULSE
FPS 2
LOOP 1
FRAME
.....####..............####.....
...########..........########...
..##########........##########..
.############......############.
.############......############.
..##########........##########..
...########..........########...
.....####..............####.....
END
FRAME
................................
.....####..............####.....
...########..........########...
..##########........##########..
..##########........##########..
...########..........########...
.....####..............####.....
................................
END
ENDANIM
```

`ID` is `01`–`16`; `NAME` is up to 24 printable ASCII characters; `FPS` is 1–10; `LOOP` is `1` to repeat until another command or `0` to play once and return to the clock. Each `FRAME` block contains exactly eight 32-pixel rows followed by `END`. Initial implementation limit: 16 frames per file, 8 KB per animation. A validator should report the file, frame number, row and expected/actual width before accepting malformed input.

## Trigger contract

The planned Home Assistant / web API trigger is `POST /api/animation` with header `X-Clock-Key` and form field `id=01`. A shared controller can send the same ID to one or both paired clocks. `mode=clock` on the existing message API will stop animation; a later UI may add an explicit stop control.

The sample above is a format example only. Before playback is implemented, validate that pixel orientation matches the existing `ClockCore::registers` mapping and add a browser sample preview plus host-side parser checks.
