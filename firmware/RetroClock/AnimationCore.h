#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#ifdef ARDUINO
#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#else
#include <string>
#endif

namespace AnimationCore {

static const size_t MAX_FRAMES = 64;
static const size_t MAX_TEXT_SIZE = 32768;
static const size_t MAX_NAME_LEN = 24;

struct Animation {
    char id[4];             // "01".."16"
    char name[MAX_NAME_LEN + 1]; // up to 24 ASCII characters + null
    uint8_t fps;            // 1..10
    bool loop;              // true: continuous, false: play once and return to clock
    uint16_t frameCount;    // supports thousands of frames
    uint32_t frames[MAX_FRAMES][8]; // 8 rows of 32 bits per frame (in-memory buffer)

    Animation() {
        clear();
    }

    void clear() {
        memset(id, 0, sizeof(id));
        memset(name, 0, sizeof(name));
        fps = 2;
        loop = true;
        frameCount = 0;
        memset(frames, 0, sizeof(frames));
    }
};

struct ParseError {
    int line;
    int frame;
    int row;
    char message[96];

    ParseError() : line(0), frame(0), row(0) {
        message[0] = '\0';
    }

    void set(int l, int f, int r, const char* msg) {
        line = l;
        frame = f;
        row = r;
        if (msg) {
            strncpy(message, msg, sizeof(message) - 1);
            message[sizeof(message) - 1] = '\0';
        } else {
            message[0] = '\0';
        }
    }
};

inline void copySafe(char* dest, const char* src, size_t maxLen) {
    if (!dest || maxLen == 0) return;
    if (!src) { dest[0] = '\0'; return; }
    size_t i = 0;
    for (; i < maxLen - 1 && src[i] != '\0'; ++i) {
        dest[i] = src[i];
    }
    dest[i] = '\0';
}

inline bool isPrintableAscii(char c) {
    return c >= 32 && c <= 126;
}

inline bool parse(const char* text, size_t len, Animation& outAnim, ParseError& err) {
    outAnim.clear();
    err.set(0, 0, 0, "");

    if (!text || len == 0) {
        err.set(1, 0, 0, "Empty animation file");
        return false;
    }
    if (len > MAX_TEXT_SIZE) {
        err.set(1, 0, 0, "File exceeds maximum size limit of 8 KB");
        return false;
    }

    enum State {
        EXPECT_HEADER,
        EXPECT_METADATA_OR_FRAME,
        IN_FRAME,
        DONE
    };

    State state = EXPECT_HEADER;
    bool hasId = false;
    bool hasName = false;
    bool hasFps = false;
    bool hasLoop = false;
    int currentFrame = 0;
    int currentRow = 0;
    int lineNum = 0;

    const char* ptr = text;
    const char* end = text + len;

    while (ptr < end && state != DONE) {
        lineNum++;
        const char* lineStart = ptr;
        while (ptr < end && *ptr != '\n' && *ptr != '\r') {
            ptr++;
        }
        size_t lineLen = ptr - lineStart;
        if (ptr < end && *ptr == '\r') ptr++;
        if (ptr < end && *ptr == '\n') ptr++;

        // Extract line without trailing whitespace/CR
        char line[128];
        if (lineLen >= sizeof(line)) {
            err.set(lineNum, currentFrame, currentRow, "Line exceeds maximum buffer length");
            return false;
        }
        memcpy(line, lineStart, lineLen);
        line[lineLen] = '\0';

        // Ignore empty lines between sections
        if (lineLen == 0 && state != IN_FRAME) {
            continue;
        }

        if (state == EXPECT_HEADER) {
            if (strcmp(line, "RETROANIM/1") != 0) {
                err.set(lineNum, 0, 0, "Missing or invalid header; expected RETROANIM/1");
                return false;
            }
            state = EXPECT_METADATA_OR_FRAME;
            continue;
        }

        if (state == EXPECT_METADATA_OR_FRAME) {
            if (strncmp(line, "ID ", 3) == 0) {
                const char* idVal = line + 3;
                while (*idVal == ' ') idVal++;
                if (strlen(idVal) != 2 || idVal[0] < '0' || idVal[0] > '1' || idVal[1] < '0' || idVal[1] > '9') {
                    err.set(lineNum, 0, 0, "Invalid ID format; expected 01 to 16");
                    return false;
                }
                int num = (idVal[0] - '0') * 10 + (idVal[1] - '0');
                if (num < 1 || num > 16) {
                    err.set(lineNum, 0, 0, "ID out of range; expected 01 to 16");
                    return false;
                }
                copySafe(outAnim.id, idVal, sizeof(outAnim.id));
                hasId = true;
                continue;
            }
            if (strncmp(line, "NAME ", 5) == 0) {
                const char* nameVal = line + 5;
                while (*nameVal == ' ') nameVal++;
                size_t nlen = strlen(nameVal);
                if (nlen == 0 || nlen > MAX_NAME_LEN) {
                    err.set(lineNum, 0, 0, "NAME must be 1 to 24 printable ASCII characters");
                    return false;
                }
                for (size_t i = 0; i < nlen; ++i) {
                    if (!isPrintableAscii(nameVal[i])) {
                        err.set(lineNum, 0, 0, "NAME contains non-printable or non-ASCII characters");
                        return false;
                    }
                }
                copySafe(outAnim.name, nameVal, sizeof(outAnim.name));
                hasName = true;
                continue;
            }
            if (strncmp(line, "FPS ", 4) == 0) {
                const char* fpsVal = line + 4;
                while (*fpsVal == ' ') fpsVal++;
                int fps = 0;
                if (sscanf(fpsVal, "%d", &fps) != 1 || fps < 1 || fps > 10) {
                    err.set(lineNum, 0, 0, "FPS out of range; expected integer 1 to 10");
                    return false;
                }
                outAnim.fps = (uint8_t)fps;
                hasFps = true;
                continue;
            }
            if (strncmp(line, "LOOP ", 5) == 0) {
                const char* loopVal = line + 5;
                while (*loopVal == ' ') loopVal++;
                if (strcmp(loopVal, "1") == 0) outAnim.loop = true;
                else if (strcmp(loopVal, "0") == 0) outAnim.loop = false;
                else {
                    err.set(lineNum, 0, 0, "LOOP must be 0 or 1");
                    return false;
                }
                hasLoop = true;
                continue;
            }
            if (strcmp(line, "FRAME") == 0) {
                if (!hasId) {
                    err.set(lineNum, 0, 0, "Missing required ID metadata before FRAME");
                    return false;
                }
                if (!hasFps) {
                    err.set(lineNum, 0, 0, "Missing required FPS metadata before FRAME");
                    return false;
                }
                if (currentFrame >= (int)MAX_FRAMES) {
                    err.set(lineNum, currentFrame + 1, 0, "Exceeded maximum of 64 frames per animation");
                    return false;
                }
                state = IN_FRAME;
                currentRow = 0;
                continue;
            }
            if (strcmp(line, "ENDANIM") == 0) {
                if (currentFrame == 0) {
                    err.set(lineNum, 0, 0, "Animation contains no frames; at least 1 FRAME required");
                    return false;
                }
                state = DONE;
                break;
            }
            char unknownMsg[64];
            snprintf(unknownMsg, sizeof(unknownMsg), "Unexpected token: %.30s", line);
            err.set(lineNum, currentFrame, currentRow, unknownMsg);
            return false;
        }

        if (state == IN_FRAME) {
            if (strcmp(line, "END") == 0) {
                if (currentRow != 8) {
                    char rowMsg[64];
                    snprintf(rowMsg, sizeof(rowMsg), "Frame %d has %d rows; exactly 8 rows required", currentFrame + 1, currentRow);
                    err.set(lineNum, currentFrame + 1, currentRow, rowMsg);
                    return false;
                }
                currentFrame++;
                state = EXPECT_METADATA_OR_FRAME;
                continue;
            }

            if (currentRow >= 8) {
                char rowMsg[64];
                snprintf(rowMsg, sizeof(rowMsg), "Frame %d exceeds 8 rows; missing END marker", currentFrame + 1);
                err.set(lineNum, currentFrame + 1, currentRow, rowMsg);
                return false;
            }

            if (lineLen != 32) {
                char lenMsg[64];
                snprintf(lenMsg, sizeof(lenMsg), "Row %d of frame %d has width %zu; expected exactly 32", currentRow + 1, currentFrame + 1, lineLen);
                err.set(lineNum, currentFrame + 1, currentRow + 1, lenMsg);
                return false;
            }

            uint32_t rowBits = 0;
            for (size_t col = 0; col < 32; ++col) {
                char c = line[col];
                if (c == '#') {
                    rowBits |= (uint32_t(1) << col);
                } else if (c == '.') {
                    // Unlit pixel
                } else {
                    char charMsg[64];
                    snprintf(charMsg, sizeof(charMsg), "Invalid character '%c' at column %zu; only '#' and '.' allowed", c, col + 1);
                    err.set(lineNum, currentFrame + 1, currentRow + 1, charMsg);
                    return false;
                }
            }
            outAnim.frames[currentFrame][currentRow] = rowBits;
            currentRow++;
            continue;
        }
    }

    if (state == IN_FRAME) {
        err.set(lineNum, currentFrame + 1, currentRow, "Unexpected end of file inside FRAME block; missing END");
        return false;
    }
    if (state != DONE) {
        err.set(lineNum, currentFrame, 0, "Missing ENDANIM terminator at end of file");
        return false;
    }

    outAnim.frameCount = (uint8_t)currentFrame;
    if (!hasName) {
        snprintf(outAnim.name, sizeof(outAnim.name), "ANIM %s", outAnim.id);
    }
    if (!hasLoop) {
        outAnim.loop = true;
    }
    return true;
}

class Player {
public:
    Player() : active(false), startedAt(0), currentFrameIdx(0), animPtr(nullptr) {
        metaAnim.clear();
    }

    ~Player() {
        stop();
    }

    void stop() {
        active = false;
        animPtr = nullptr;
        currentFrameIdx = 0;
#ifdef ARDUINO
        if (streamFile) {
            streamFile.close();
        }
#endif
    }

    void start(const Animation* anim, uint32_t nowMs) {
        stop();
        if (!anim || anim->frameCount == 0) {
            return;
        }
        animPtr = anim;
        metaAnim = *anim;
        startedAt = nowMs;
        currentFrameIdx = 0;

#ifdef ARDUINO
        if (anim->id[0]) {
            char fsPath[24];
            snprintf(fsPath, sizeof(fsPath), "/anim_%s.bin", anim->id);
            if (LittleFS.exists(fsPath)) {
                streamFile = LittleFS.open(fsPath, "r");
                if (streamFile && streamFile.size() >= 30) {
                    size_t fileFrames = (streamFile.size() - 30) / 32;
                    if (fileFrames > 0) {
                        metaAnim.frameCount = (uint16_t)fileFrames;
                    }
                }
            }
        }
#endif
        active = (metaAnim.frameCount > 0);
    }

    bool isActive() const {
        return active;
    }

    const Animation* getAnimation() const {
        return &metaAnim;
    }

    uint16_t getCurrentFrameIndex() const {
        return currentFrameIdx;
    }

    // Evaluates current frame given current time millis.
    // Streams from LittleFS if file is open, otherwise uses RAM buffer.
    bool getFrame(uint32_t nowMs, uint32_t outFrame[8]) {
        if (!active || metaAnim.frameCount == 0) {
            memset(outFrame, 0, 8 * sizeof(uint32_t));
            return false;
        }

        uint32_t elapsed = nowMs - startedAt;
        uint32_t frameDurationMs = (metaAnim.fps > 0) ? (1000 / metaAnim.fps) : 500;
        if (frameDurationMs == 0) frameDurationMs = 100;

        uint32_t frameIndex = elapsed / frameDurationMs;

        if (metaAnim.loop) {
            currentFrameIdx = frameIndex % metaAnim.frameCount;
        } else {
            if (frameIndex >= metaAnim.frameCount) {
                // Play-once animation finished; return to clock
                stop();
                memset(outFrame, 0, 8 * sizeof(uint32_t));
                return false;
            }
            currentFrameIdx = (uint16_t)frameIndex;
        }

#ifdef ARDUINO
        if (streamFile) {
            size_t offset = 30 + (size_t)currentFrameIdx * 32;
            if (streamFile.seek(offset, SeekSet)) {
                uint8_t raw[32];
                if (streamFile.read(raw, 32) == 32) {
                    for (int r = 0; r < 8; ++r) {
                        outFrame[r] = uint32_t(raw[r * 4 + 0]) |
                                     (uint32_t(raw[r * 4 + 1]) << 8) |
                                     (uint32_t(raw[r * 4 + 2]) << 16) |
                                     (uint32_t(raw[r * 4 + 3]) << 24);
                    }
                    return true;
                }
            }
        }
#endif
        if (animPtr && currentFrameIdx < animPtr->frameCount) {
            memcpy(outFrame, animPtr->frames[currentFrameIdx], 8 * sizeof(uint32_t));
            return true;
        }

        memset(outFrame, 0, 8 * sizeof(uint32_t));
        return false;
    }

private:
    bool active;
    uint32_t startedAt;
    uint16_t currentFrameIdx;
    const Animation* animPtr;
    Animation metaAnim;
#ifdef ARDUINO
    File streamFile;
#endif
};

inline size_t serializeBinary(const Animation& anim, uint8_t* outBuf, size_t maxLen) {
    if (!outBuf || maxLen < 30) return 0;
    size_t saveFrames = anim.frameCount < MAX_FRAMES ? anim.frameCount : MAX_FRAMES;
    size_t needed = 30 + saveFrames * 32;
    if (maxLen < needed) return 0;

    memset(outBuf, 0, maxLen);
    memcpy(outBuf, anim.id, 2);
    memcpy(outBuf + 2, anim.name, 25);
    outBuf[26] = (anim.frameCount >> 8) & 0xFF;
    outBuf[27] = anim.fps;
    outBuf[28] = anim.loop ? 1 : 0;
    outBuf[29] = anim.frameCount & 0xFF;

    for (size_t f = 0; f < saveFrames; ++f) {
        for (size_t r = 0; r < 8; ++r) {
            uint32_t bits = anim.frames[f][r];
            size_t offset = 30 + (f * 32) + (r * 4);
            outBuf[offset + 0] = (bits >> 0) & 0xFF;
            outBuf[offset + 1] = (bits >> 8) & 0xFF;
            outBuf[offset + 2] = (bits >> 16) & 0xFF;
            outBuf[offset + 3] = (bits >> 24) & 0xFF;
        }
    }
    return needed;
}

inline bool deserializeBinary(const uint8_t* inBuf, size_t len, Animation& outAnim) {
    outAnim.clear();
    if (!inBuf || len < 30) return false;

    memcpy(outAnim.id, inBuf, 2);
    outAnim.id[2] = '\0';
    memcpy(outAnim.name, inBuf + 2, 25);
    outAnim.name[24] = '\0';
    outAnim.fps = inBuf[27];
    outAnim.loop = inBuf[28] != 0;
    uint16_t fc = uint16_t(inBuf[29]) | (uint16_t(inBuf[26]) << 8);
    if (fc == 0 && len >= 62) {
        fc = (len - 30) / 32;
    }
    outAnim.frameCount = fc;

    if (outAnim.fps < 1 || outAnim.fps > 10) outAnim.fps = 2;

    size_t loadFrames = (outAnim.frameCount < MAX_FRAMES) ? outAnim.frameCount : MAX_FRAMES;
    for (size_t f = 0; f < loadFrames; ++f) {
        for (size_t r = 0; r < 8; ++r) {
            size_t offset = 30 + (f * 32) + (r * 4);
            uint32_t bits = uint32_t(inBuf[offset + 0]) |
                            (uint32_t(inBuf[offset + 1]) << 8) |
                            (uint32_t(inBuf[offset + 2]) << 16) |
                            (uint32_t(inBuf[offset + 3]) << 24);
            outAnim.frames[f][r] = bits;
        }
    }
    return true;
}

#ifdef ARDUINO
inline String serializeText(const Animation& anim) {
    String out = "RETROANIM/1\n";
    out += "ID "; out += anim.id; out += "\n";
    out += "NAME "; out += anim.name; out += "\n";
    out += "FPS "; out += String(anim.fps); out += "\n";
    out += "LOOP "; out += anim.loop ? "1\n" : "0\n";
    for (size_t f = 0; f < anim.frameCount; ++f) {
        out += "FRAME\n";
        for (size_t r = 0; r < 8; ++r) {
            char row[33];
            for (size_t c = 0; c < 32; ++c) {
                row[c] = (anim.frames[f][r] & (uint32_t(1) << c)) ? '#' : '.';
            }
            row[32] = '\0';
            out += row;
            out += "\n";
        }
        out += "END\n";
    }
    out += "ENDANIM\n";
    return out;
}
#else
inline std::string serializeText(const Animation& anim) {
    std::string out = "RETROANIM/1\n";
    out += "ID "; out += anim.id; out += "\n";
    out += "NAME "; out += anim.name; out += "\n";
    out += "FPS "; out += std::to_string(anim.fps); out += "\n";
    out += "LOOP "; out += anim.loop ? "1\n" : "0\n";
    for (size_t f = 0; f < anim.frameCount; ++f) {
        out += "FRAME\n";
        for (size_t r = 0; r < 8; ++r) {
            char row[33];
            for (size_t c = 0; c < 32; ++c) {
                row[c] = (anim.frames[f][r] & (uint32_t(1) << c)) ? '#' : '.';
            }
            row[32] = '\0';
            out += row;
            out += "\n";
        }
        out += "END\n";
    }
    out += "ENDANIM\n";
    return out;
}
#endif

} // namespace AnimationCore
