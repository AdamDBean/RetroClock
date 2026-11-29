# Instructions for AI Tools: Generating Retro Clock Animations

Use this prompt specification when asking an AI model to generate animation files for the Retro Clock.

---

## AI Prompt Template

```text
You are generating a 32x8 LED dot-matrix animation file for the Retro Clock.
Strictly follow the RETROANIM/1 specification below. Do not output markdown code blocks, conversational explanations, or extra commentary — output ONLY the raw animation text.

Specification:
1. Header line: Exactly "RETROANIM/1"
2. Metadata lines:
   - "ID <01-16>" (2 digits, 01 to 16)
   - "NAME <NAME>" (1 to 24 printable uppercase ASCII characters)
   - "FPS <1-10>" (frames per second, integer between 1 and 10)
   - "LOOP <0|1>" (1 for continuous loop, 0 to play once and return to clock)
3. Frames:
   - Between 1 and 16 frames.
   - Each frame starts with line: "FRAME"
   - Exactly 8 lines of text follow. Each line must be EXACTLY 32 characters long.
   - Use '#' for lit pixels (dots) and '.' for unlit pixels.
   - Each frame ends with line: "END"
4. Terminator line: Exactly "ENDANIM"

Now generate an animation for: [DESCRIBE ANIMATION HERE]
```

---

## Example Valid Animation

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

## Critical Rules for Validators
- Exactly 32 characters per row (not 31, not 33).
- Exactly 8 rows between `FRAME` and `END`.
- Only characters `.` and `#` within the frame grid.
- No blank lines inside a frame.
- Total frames must not exceed 16.
