#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "TextCore.h"
#include "AnimationCore.h"

namespace MessageSequence {

const size_t MAX_SEGMENTS = 8;
const size_t MAX_SEGMENT_TEXT = 160;

enum SegmentType {
    SEG_TEXT,
    SEG_ANIM
};

struct Segment {
    SegmentType type;
    char text[MAX_SEGMENT_TEXT];
    int animSlot;       // 0..15
    uint8_t animLoops;  // default 2 loops
};

inline int lookupAnimationSlot(const char* cmd, const AnimationCore::Animation* slots, size_t slotCount) {
    if (!cmd || !cmd[0]) return -1;
    
    // Check aliases
    if (strcasecmp(cmd, "heart") == 0 || strcasecmp(cmd, "pulse") == 0) return 0;
    if (strcasecmp(cmd, "sinewave") == 0 || strcasecmp(cmd, "wave_sine") == 0) return 1;
    if (strcasecmp(cmd, "countdown") == 0) return 2;
    if (strcasecmp(cmd, "eyes") == 0 || strcasecmp(cmd, "blink") == 0) return 3;
    if (strcasecmp(cmd, "wave") == 0 || strcasecmp(cmd, "hi") == 0 || strcasecmp(cmd, "hello") == 0) return 4;
    if (strcasecmp(cmd, "pacman") == 0 || strcasecmp(cmd, "ghost") == 0) return 5;
    if (strcasecmp(cmd, "cat") == 0 || strcasecmp(cmd, "kitty") == 0) return 6;
    if (strcasecmp(cmd, "fireworks") == 0 || strcasecmp(cmd, "party") == 0 || strcasecmp(cmd, "celebrate") == 0) return 7;
    if (strcasecmp(cmd, "coffee") == 0 || strcasecmp(cmd, "cup") == 0 || strcasecmp(cmd, "tea") == 0) return 8;

    // Check slot:XX or anim:XX
    if (strncasecmp(cmd, "slot:", 5) == 0 || strncasecmp(cmd, "anim:", 5) == 0) {
        int idx = atoi(cmd + 5) - 1;
        if (idx >= 0 && idx < int(slotCount)) return idx;
    }

    // Check pure number (1..16 or 01..16)
    bool allDigits = true;
    for (size_t i = 0; cmd[i]; ++i) {
        if (!isdigit((unsigned char)cmd[i])) { allDigits = false; break; }
    }
    if (allDigits) {
        int idx = atoi(cmd) - 1;
        if (idx >= 0 && idx < int(slotCount)) return idx;
    }

    // Check slot names
    if (slots) {
        for (size_t s = 0; s < slotCount; ++s) {
            if (slots[s].frameCount > 0 && strcasecmp(cmd, slots[s].name) == 0) {
                return int(s);
            }
        }
    }
    return -1;
}

inline size_t parseSegments(const char* input, const AnimationCore::Animation* slots, size_t slotCount, Segment* outSegments, size_t maxSegments) {
    if (!input || !outSegments || maxSegments == 0) return 0;
    
    size_t count = 0;
    char buffer[TextCore::MAX_TEXT + 1];
    strncpy(buffer, input, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    char curText[MAX_SEGMENT_TEXT];
    curText[0] = '\0';
    size_t curTextLen = 0;

    char* token = strtok(buffer, " \t\r\n");
    while (token != nullptr) {
        bool isAnim = false;
        if (token[0] == '/' && token[1] != '\0') {
            size_t tokenLen = strlen(token);
            size_t endIdx = tokenLen;
            while (endIdx > 1 && (token[endIdx - 1] == '!' || token[endIdx - 1] == '?' || token[endIdx - 1] == ',' || token[endIdx - 1] == '.' || token[endIdx - 1] == ';')) {
                endIdx--;
            }
            char cleanCmd[32];
            size_t cmdLen = endIdx - 1;
            if (cmdLen >= sizeof(cleanCmd)) cmdLen = sizeof(cleanCmd) - 1;
            memcpy(cleanCmd, token + 1, cmdLen);
            cleanCmd[cmdLen] = '\0';

            char trailingPunct[8];
            size_t punctLen = tokenLen - endIdx;
            if (punctLen >= sizeof(trailingPunct)) punctLen = sizeof(trailingPunct) - 1;
            if (punctLen > 0) memcpy(trailingPunct, token + endIdx, punctLen);
            trailingPunct[punctLen] = '\0';

            int slot = lookupAnimationSlot(cleanCmd, slots, slotCount);
            if (slot >= 0) {
                isAnim = true;
                if (curTextLen > 0 && count < maxSegments) {
                    outSegments[count].type = SEG_TEXT;
                    strncpy(outSegments[count].text, curText, sizeof(outSegments[count].text) - 1);
                    outSegments[count].text[sizeof(outSegments[count].text) - 1] = '\0';
                    count++;
                    curText[0] = '\0';
                    curTextLen = 0;
                }
                if (count < maxSegments) {
                    outSegments[count].type = SEG_ANIM;
                    outSegments[count].text[0] = '\0';
                    outSegments[count].animSlot = slot;
                    outSegments[count].animLoops = 2; // 2 loops default
                    count++;
                }
                if (punctLen > 0) {
                    strncpy(curText, trailingPunct, sizeof(curText) - 1);
                    curTextLen = punctLen;
                }
            }
        }

        if (!isAnim) {
            size_t tLen = strlen(token);
            if (curTextLen + tLen + (curTextLen > 0 ? 1 : 0) >= sizeof(curText) - 1) {
                if (curTextLen > 0 && count < maxSegments) {
                    outSegments[count].type = SEG_TEXT;
                    strncpy(outSegments[count].text, curText, sizeof(outSegments[count].text) - 1);
                    outSegments[count].text[sizeof(outSegments[count].text) - 1] = '\0';
                    count++;
                    curText[0] = '\0';
                    curTextLen = 0;
                }
            }
            if (curTextLen + tLen + (curTextLen > 0 ? 1 : 0) < sizeof(curText) - 1) {
                if (curTextLen > 0) curText[curTextLen++] = ' ';
                memcpy(curText + curTextLen, token, tLen);
                curTextLen += tLen;
                curText[curTextLen] = '\0';
            }
        }
        token = strtok(nullptr, " \t\r\n");
    }

    if (curTextLen > 0 && count < maxSegments) {
        outSegments[count].type = SEG_TEXT;
        strncpy(outSegments[count].text, curText, sizeof(outSegments[count].text) - 1);
        outSegments[count].text[sizeof(outSegments[count].text) - 1] = '\0';
        count++;
    }
    return count;
}

class Sequencer {
public:
    Segment segments[MAX_SEGMENTS];
    size_t segmentCount;
    size_t currentIdx;
    uint32_t segmentStartedAt;
    uint32_t messageStartedAt;
    uint32_t durationMs;
    uint16_t speed;
    uint16_t cycleIntervalMs;
    bool active;
    bool alternate;
    bool stopAfterOnce;
    bool inCycleClockPhase;
    uint32_t cyclePhaseStartedAt;

    TextCore::Message textPlayer;
    AnimationCore::Player animPlayer;
    const AnimationCore::Animation* slotsPtr;
    size_t slotCount;

    Sequencer() : segmentCount(0), currentIdx(0), segmentStartedAt(0), messageStartedAt(0),
                  durationMs(0), speed(40), cycleIntervalMs(1000), active(false),
                  alternate(false), stopAfterOnce(false), inCycleClockPhase(false), cyclePhaseStartedAt(0),
                  slotsPtr(nullptr), slotCount(0) {}

    void setSlots(const AnimationCore::Animation* slots, size_t count) {
        slotsPtr = slots;
        slotCount = count;
    }

    template<class Glyph>
    void start(const char* text, bool cycle, uint16_t spd, uint32_t durMs, uint16_t interval, uint32_t nowMs, Glyph glyph, bool once = false) {
        segmentCount = parseSegments(text, slotsPtr, slotCount, segments, MAX_SEGMENTS);
        if (segmentCount == 0) {
            stop();
            return;
        }
        currentIdx = 0;
        speed = spd ? spd : 40;
        durationMs = durMs;
        cycleIntervalMs = interval ? interval : 1000;
        alternate = cycle;
        stopAfterOnce = once;
        inCycleClockPhase = false;
        messageStartedAt = nowMs;
        active = true;
        initCurrentSegment(nowMs, glyph);
    }

    void stop() {
        active = false;
        segmentCount = 0;
        currentIdx = 0;
        textPlayer.stop();
        animPlayer.stop();
        inCycleClockPhase = false;
    }

    bool isActive() const {
        return active;
    }

    bool isInClockPhase() const {
        return active && inCycleClockPhase;
    }

    template<class Glyph>
    void update(uint32_t nowMs, Glyph glyph) {
        if (!active) return;
        if (durationMs > 0 && uint32_t(nowMs - messageStartedAt) >= durationMs) {
            stop();
            return;
        }

        if (inCycleClockPhase) {
            if (uint32_t(nowMs - cyclePhaseStartedAt) >= cycleIntervalMs) {
                inCycleClockPhase = false;
                currentIdx = 0;
                initCurrentSegment(nowMs, glyph);
            }
            return;
        }

        if (currentIdx >= segmentCount) {
            if (stopAfterOnce) {
                stop();
                return;
            } else if (alternate) {
                inCycleClockPhase = true;
                cyclePhaseStartedAt = nowMs;
                return;
            } else {
                currentIdx = 0;
                initCurrentSegment(nowMs, glyph);
                return;
            }
        }

        const Segment& seg = segments[currentIdx];
        if (seg.type == SEG_TEXT) {
            uint32_t elapsed = uint32_t(nowMs - segmentStartedAt);
            uint32_t totalNeeded;
            if (textPlayer.width <= 32) {
                totalNeeded = 2000;
            } else {
                totalNeeded = (uint32_t(textPlayer.width) + 32) * uint32_t(textPlayer.stepMs);
            }
            if (elapsed >= totalNeeded) {
                advanceSegment(nowMs, glyph);
            }
        } else if (seg.type == SEG_ANIM) {
            uint32_t elapsed = uint32_t(nowMs - segmentStartedAt);
            const AnimationCore::Animation* a = (seg.animSlot >= 0 && seg.animSlot < int(slotCount)) ? &slotsPtr[seg.animSlot] : nullptr;
            uint32_t totalNeeded = 2500;
            if (a && a->frameCount > 0 && a->fps > 0) {
                uint32_t oneLoopMs = (uint32_t(a->frameCount) * 1000) / a->fps;
                totalNeeded = oneLoopMs * (seg.animLoops ? seg.animLoops : 2);
                if (totalNeeded < 1800) totalNeeded = 1800;
            }
            if (elapsed >= totalNeeded) {
                advanceSegment(nowMs, glyph);
            }
        }
    }

    template<class Glyph>
    void advanceSegment(uint32_t nowMs, Glyph glyph) {
        currentIdx++;
        if (currentIdx >= segmentCount) {
            if (stopAfterOnce) {
                stop();
                return;
            } else if (alternate) {
                inCycleClockPhase = true;
                cyclePhaseStartedAt = nowMs;
                textPlayer.stop();
                animPlayer.stop();
                return;
            } else {
                currentIdx = 0;
            }
        }
        initCurrentSegment(nowMs, glyph);
    }

    template<class Glyph>
    void initCurrentSegment(uint32_t nowMs, Glyph glyph) {
        segmentStartedAt = nowMs;
        if (currentIdx >= segmentCount) return;

        const Segment& seg = segments[currentIdx];
        if (seg.type == SEG_TEXT) {
            animPlayer.stop();
            textPlayer.start(seg.text, strlen(seg.text), nowMs, speed, 0, glyph);
        } else if (seg.type == SEG_ANIM) {
            textPlayer.stop();
            if (seg.animSlot >= 0 && seg.animSlot < int(slotCount) && slotsPtr) {
                animPlayer.start(&slotsPtr[seg.animSlot], nowMs);
            }
        }
    }

    void render(uint32_t rows[8], uint32_t nowMs) {
        if (!active || inCycleClockPhase) return;
        if (currentIdx >= segmentCount) return;

        const Segment& seg = segments[currentIdx];
        if (seg.type == SEG_TEXT) {
            textPlayer.frame(rows, nowMs);
        } else if (seg.type == SEG_ANIM && animPlayer.isActive()) {
            animPlayer.getFrame(nowMs, rows);
        }
    }
};

}
