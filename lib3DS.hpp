// lib3DS.hpp - a small "C with classes" layer over citro2d / libctru.
// Header only. Link with: -lcitro2d -lcitro3d -lctru -lm
#pragma once

#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <sys/stat.h>
#include <string.h>
#include <strings.h>

namespace lib3DS {

const int TOP_W = 400, BOTTOM_W = 320, SCREEN_H = 240;

// Per-frame limits, shared by both screens. Every glyph is also one object.
const int MAX_GLYPHS = 4096;
const int MAX_OBJECTS = 8192;   // glyphs + sprites + shapes

struct Color {
    u32 value;
    Color() : value(0) {}     // fully transparent
    // Custom colors:  Color(255, 128, 0)   Color::hex(0xFF8000)   Color::mix(a, b, 0.5f)
    static Color hex(u32 rgb, u8 a = 255) {
        return Color((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, a);
    }
    // t = 0 gives a, t = 1 gives b. Good for fades and color cycling.
    static Color mix(Color a, Color b, float t) {
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        return Color(blend(a.red(), b.red(), t), blend(a.green(), b.green(), t),
                     blend(a.blue(), b.blue(), t), blend(a.alpha(), b.alpha(), t));
    }
    Color withAlpha(u8 a) const { return Color(red(), green(), blue(), a); }
    u8 red() const   { return value & 0xFF; }
    u8 green() const { return (value >> 8) & 0xFF; }
    u8 blue() const  { return (value >> 16) & 0xFF; }
    u8 alpha() const { return (value >> 24) & 0xFF; }

private:
    static u8 blend(u8 a, u8 b, float t) { return (u8)(a + (b - a) * t + 0.5f); }
public:
    Color(u8 r, u8 g, u8 b, u8 a = 255) : value(C2D_Color32(r, g, b, a)) {}
};

namespace Colors {
    const Color White(255, 255, 255), Black(0, 0, 0), Gray(128, 128, 128),
                Red(230, 50, 50), Green(50, 200, 80), Blue(50, 100, 230),
                Yellow(250, 220, 50);
}

namespace Key {
    const u32 A = KEY_A, B = KEY_B, X = KEY_X, Y = KEY_Y, L = KEY_L, R = KEY_R,
              Start = KEY_START, Select = KEY_SELECT, Touch = KEY_TOUCH,
              Up = KEY_UP, Down = KEY_DOWN,       // D-pad or Circle Pad
              Left = KEY_LEFT, Right = KEY_RIGHT;
}

// Shared text buffer, created and freed by App.
inline C2D_TextBuf& textBuffer() {
    static C2D_TextBuf buf = nullptr;
    return buf;
}

inline Result& audioResult() {
    static Result result = -1;
    return result;
}

inline bool& audioReady() {
    static bool ready = false;
    return ready;
}

// Create ONE App, first thing in main(), so it is destroyed last.
class App {
public:
    App() {
        gfxInitDefault();
        romfsOk = R_SUCCEEDED(romfsInit());
        C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
        C2D_Init(MAX_OBJECTS);
        C2D_Prepare();
        topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
        bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
        textBuffer() = C2D_TextBufNew(MAX_GLYPHS);
        audioResult() = ndspInit();
        audioReady() = R_SUCCEEDED(audioResult());
    }
    ~App() {
        disableGyro();
        if (audioReady()) ndspExit();
        audioReady() = false;
        C2D_TextBufDelete(textBuffer());
        C2D_Fini();
        C3D_Fini();
        if (romfsOk) romfsExit();
        gfxExit();
    }
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Use as the main loop condition. Also reads input.
    bool running() {
        if (inFrame) show();      // in case show() was forgotten
        if (quitting || !aptMainLoop()) return false;
        hidScanInput();
        tick();
        return true;
    }
    // Seconds the last frame took (capped at 0.25). Multiply movement by it.
    float deltaTime() const { return dt; }
    float fps() const { return fpsAverage; }
    void quit() { quitting = true; }
    // False if audio could not start (usually a missing DSP firmware dump).
    bool soundOk() const { return audioReady(); }
    // Why audio isn't working, in words you can show on screen.
    const char* soundStatus() const {
        static char text[64];
        if (audioReady()) return "Audio ready";
        if (R_DESCRIPTION(audioResult()) == RD_NOT_FOUND)
            return "No audio: sdmc:/3ds/dspfirm.cdc not found";
        snprintf(text, sizeof(text), "No audio: error %08lX", (unsigned long)audioResult());
        return text;
    }
    // False if romfs:/ could not be mounted (no RomFS in this build, or run as .elf).
    bool romfsMounted() const { return romfsOk; }

    // Input
    bool pressed(u32 key) const  { return hidKeysDown() & key; }
    bool held(u32 key) const     { return hidKeysHeld() & key; }
    bool released(u32 key) const { return hidKeysUp() & key; }
    int touchX() const { return touch().px; }   // 0 when not touching
    int touchY() const { return touch().py; }
    float stickX() const { return axis(pad().dx); }   // -1 left, +1 right
    float stickY() const { return -axis(pad().dy); }  // -1 up,   +1 down

    // Gyroscope: off until enabled. Rates are in degrees per second.
    bool enableGyro() {
        if (gyroActive) return true;
        if (R_FAILED(HIDUSER_GetGyroscopeRawToDpsCoefficient(&gyroCoeff)) ||
            gyroCoeff == 0 || R_FAILED(HIDUSER_EnableGyroscope()))
            return false;
        gyroActive = true;
        return true;
    }
    void disableGyro() {
        if (gyroActive) HIDUSER_DisableGyroscope();
        gyroActive = false;
    }
    // Hold the console still: takes about half a second and removes drift.
    void calibrateGyro() {
        if (!gyroActive) return;
        float p = 0, y = 0, r = 0;
        for (int i = 0; i < 30; i++) {
            gspWaitForVBlank();
            angularRate g = gyro();
            p += g.y;
            y += g.z;
            r += g.x;
        }
        zeroPitch = p / 30;
        zeroYaw = y / 30;
        zeroRoll = r / 30;
    }
    float gyroPitch() const { return rate(gyro().y, zeroPitch); }  // tilt
    float gyroYaw() const   { return rate(gyro().z, zeroYaw); }    // turn
    float gyroRoll() const  { return rate(gyro().x, zeroRoll); }   // steer

    // Pick a screen, draw on it, then call show() once per loop.
    void top(Color clear = Colors::Black)    { select(topTarget, clear); }
    void bottom(Color clear = Colors::Black) { select(bottomTarget, clear); }
    void show() {
        if (inFrame) C3D_FrameEnd(0);
        else gspWaitForVBlank();
        inFrame = false;
    }

private:
    C3D_RenderTarget* topTarget;
    C3D_RenderTarget* bottomTarget;
    bool inFrame = false, quitting = false, romfsOk = false;
    bool gyroActive = false;
    u64 lastTick = 0;
    float dt = 0, fpsAverage = 0;

    void tick() {
        u64 now = svcGetSystemTick();
        if (lastTick) {
            dt = (now - lastTick) / (float)SYSCLOCK_ARM11;
            if (dt > 0.25f) dt = 0.25f;
            if (dt > 0)
                fpsAverage = fpsAverage == 0 ? 1.0f / dt : fpsAverage * 0.9f + 0.1f / dt;
        }
        lastTick = now;
    }
    float gyroCoeff = 0, zeroPitch = 0, zeroYaw = 0, zeroRoll = 0;

    static angularRate gyro() { angularRate g; hidGyroRead(&g); return g; }
    float rate(int raw, float zero) const {
        if (!gyroActive) return 0;
        float dps = (raw - zero) / gyroCoeff;
        return fabsf(dps) < 1.0f ? 0 : dps;   // ignore sensor noise
    }

    void select(C3D_RenderTarget* target, Color clear) {
        if (!inFrame) {
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TextBufClear(textBuffer());
            inFrame = true;
        }
        C2D_TargetClear(target, clear.value);
        C2D_SceneBegin(target);
        C2D_ViewReset();          // no camera carries over between screens
    }
    static touchPosition touch() { touchPosition t; hidTouchRead(&t); return t; }
    static circlePosition pad()  { circlePosition p; hidCircleRead(&p); return p; }
    static float axis(int raw) {
        if (raw > -20 && raw < 20) return 0.0f;   // dead zone
        float v = raw / 150.0f;
        if (v > 1.0f) return 1.0f;
        if (v < -1.0f) return -1.0f;
        return v;
    }
};

// Loads a .bcfnt file, or give the name of a .ttf from the fonts/ folder
// (make converts it). If loading fails, text uses the system font.
class Font {
public:
    explicit Font(const char* path) : font(load(path)) {}
    ~Font() { if (font) C2D_FontFree(font); }
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    bool ok() const { return font != nullptr; }
    C2D_Font raw() const { return font; }

private:
    C2D_Font font;

    static C2D_Font load(const char* path) {
        size_t len = strlen(path);
        if (len < 4 || strcasecmp(path + len - 4, ".ttf") != 0)
            return C2D_FontLoad(path);
        const char* name = path + len;
        while (name > path && name[-1] != '/' && name[-1] != ':') name--;
        char out[256];
        snprintf(out, sizeof(out), "romfs:/ttfbcfnt/%.*s.bcfnt",
                 (int)(path + len - 4 - name), name);
        return C2D_FontLoad(out);
    }
};

namespace Draw {
    inline void rect(float x, float y, float w, float h, Color c) {
        C2D_DrawRectSolid(x, y, 0, w, h, c.value);
    }
    inline void circle(float x, float y, float radius, Color c) {
        C2D_DrawCircleSolid(x, y, 0, radius, c.value);
    }
    inline void line(float x1, float y1, float x2, float y2, Color c, float thick = 1) {
        C2D_DrawLine(x1, y1, c.value, x2, y2, c.value, thick, 0);
    }
    inline void triangle(float x1, float y1, float x2, float y2,
                         float x3, float y3, Color c) {
        C2D_DrawTriangle(x1, y1, c.value, x2, y2, c.value, x3, y3, c.value, 0);
    }

    // Draws a UTF-8 string as is. maxWidth > 0 turns on word wrap.
    inline void textRun(C2D_Font font, float x, float y, float size, Color c,
                        float maxWidth, const char* str) {
        C2D_Text t;
        C2D_TextFontParse(&t, font, textBuffer(), str);   // null = system font
        C2D_TextOptimize(&t);
        if (maxWidth > 0)
            C2D_DrawText(&t, C2D_WithColor | C2D_WordWrap, x, y, 0, size, size,
                         c.value, maxWidth);
        else
            C2D_DrawText(&t, C2D_WithColor, x, y, 0, size, size, c.value);
    }

    inline void textArgs(C2D_Font font, float x, float y, float size, Color c,
                         const char* fmt, va_list args) {
        char str[1024];
        vsnprintf(str, sizeof(str), fmt, args);
        textRun(font, x, y, size, c, 0, str);
    }

    // No formatting and no length limit from a copy: safe for dialogue containing '%'.
    inline void textRaw(float x, float y, float size, Color c, const char* str) {
        textRun(nullptr, x, y, size, c, 0, str);
    }
    inline void textRaw(const Font& font, float x, float y, float size, Color c,
                        const char* str) {
        textRun(font.raw(), x, y, size, c, 0, str);
    }

    // Like textRaw, but breaks lines between words to fit maxWidth pixels.
    inline void textWrapped(float x, float y, float size, Color c, float maxWidth,
                            const char* str) {
        textRun(nullptr, x, y, size, c, maxWidth, str);
    }
    inline void textWrapped(const Font& font, float x, float y, float size, Color c,
                            float maxWidth, const char* str) {
        textRun(font.raw(), x, y, size, c, maxWidth, str);
    }

    // Centered on x (the middle of the text lands on x). One line works best.
    inline void textCenteredRun(C2D_Font font, float x, float y, float size,
                                Color c, const char* str) {
        C2D_Text t;
        C2D_TextFontParse(&t, font, textBuffer(), str);   // null = system font
        C2D_TextOptimize(&t);
        float w = 0, h = 0;
        C2D_TextGetDimensions(&t, size, size, &w, &h);
        C2D_DrawText(&t, C2D_WithColor, x - w / 2, y, 0, size, size, c.value);
    }
    inline void textCentered(float x, float y, float size, Color c, const char* str) {
        textCenteredRun(nullptr, x, y, size, c, str);
    }
    inline void textCentered(const Font& font, float x, float y, float size,
                             Color c, const char* str) {
        textCenteredRun(font.raw(), x, y, size, c, str);
    }

    // printf-style text, e.g. Draw::text(10, 10, 0.5f, Colors::White, "Score: %d", s);
    __attribute__((format(printf, 5, 6)))
    inline void text(float x, float y, float size, Color c, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        textArgs(nullptr, x, y, size, c, fmt, args);
        va_end(args);
    }

    // Same, with your own font as the first argument.
    __attribute__((format(printf, 6, 7)))
    inline void text(const Font& font, float x, float y, float size, Color c,
                     const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        textArgs(font.raw(), x, y, size, c, fmt, args);
        va_end(args);
    }
}

// Loads a .t3x file. Must stay alive while its sprites are in use.
class SpriteSheet {
public:
    explicit SpriteSheet(const char* path) : sheet(C2D_SpriteSheetLoad(path)) {}
    // For a .t3x built into the program from the data/ folder.
    SpriteSheet(const void* data, size_t size)
        : sheet(C2D_SpriteSheetLoadFromMem(data, size)) {}
    ~SpriteSheet() { if (sheet) C2D_SpriteSheetFree(sheet); }
    SpriteSheet(const SpriteSheet&) = delete;
    SpriteSheet& operator=(const SpriteSheet&) = delete;

    bool ok() const { return sheet != nullptr; }
    int count() const { return sheet ? (int)C2D_SpriteSheetCount(sheet) : 0; }
    C2D_SpriteSheet raw() const { return sheet; }

private:
    C2D_SpriteSheet sheet;
};

// How a sprite's tint combines with its image (see Sprite::setTint).
//   Solid:    the image's shape in one flat color (best for recoloring)
//   Multiply: image color times tint color
enum class TintMode { Solid, Multiply };

// Change the public fields, then call draw(). x,y is the sprite's CENTER.
class Sprite {
public:
    float x = 0, y = 0;
    float scale = 1;
    float angle = 0;          // degrees
    bool flipX = false;

    Sprite(const SpriteSheet& sheet, int index = 0) { setImage(sheet, index); }

    // Also useful for animation: change the frame at any time.
    void setImage(const SpriteSheet& sheet, int index) {
        if (index < 0 || index >= sheet.count()) return;
        C2D_SpriteFromSheet(&sprite, sheet.raw(), index);
        C2D_SpriteSetCenter(&sprite, 0.5f, 0.5f);
        loaded = true;
    }
    // Recolor the sprite. The color's alpha also makes it see-through.
    // blend: 1 = full tint, 0 = none. Call clearTint() to go back to normal.
    void setTint(Color c, float blend = 1.0f, TintMode mode = TintMode::Solid) {
        tint = c;
        tintBlend = blend;
        tintMode = mode;
        tinted = true;
    }
    void clearTint() { tinted = false; }

    float width() const  { return loaded ? sprite.image.subtex->width * scale : 0; }
    float height() const { return loaded ? sprite.image.subtex->height * scale : 0; }

    void draw() {
        if (!loaded) return;
        C2D_SpriteSetPos(&sprite, x, y);
        C2D_SpriteSetScale(&sprite, flipX ? -scale : scale, scale);
        C2D_SpriteSetRotationDegrees(&sprite, angle);
        if (!tinted) {
            C2D_DrawSprite(&sprite);
            return;
        }
        C2D_ImageTint t;
        C2D_PlainImageTint(&t, tint.value, tintBlend);
        C2D_SetTintMode(tintMode == TintMode::Multiply ? C2D_TintMult : C2D_TintSolid);
        C2D_DrawSpriteTinted(&sprite, &t);
        C2D_SetTintMode(C2D_TintSolid);      // back to the default
    }
    // Box collision (ignores rotation).
    bool touches(const Sprite& o) const {
        return fabsf(x - o.x) * 2 < width() + o.width() &&
               fabsf(y - o.y) * 2 < height() + o.height();
    }

private:
    C2D_Sprite sprite = {};
    bool loaded = false;
    bool tinted = false;
    Color tint;
    float tintBlend = 1;
    TintMode tintMode = TintMode::Solid;
};

// Scrolling camera. x,y is the world position of the screen's top-left corner.
// Draw the world between begin() and end(), then draw the HUD after end().
class GameCamera {
public:
    float x = 0, y = 0;

    explicit GameCamera(int viewWidth = TOP_W) : viewW(viewWidth) {}

    // Stop at the level's edges. 0 means no limit on that axis.
    void setBounds(float levelWidth, float levelHeight) {
        levelW = levelWidth;
        levelH = levelHeight;
        clamp();
    }
    // Center on a target. smooth: 1 = instant, 0.1 = gentle (per frame).
    void follow(float targetX, float targetY, float smooth = 1.0f) {
        x += (targetX - viewW / 2.0f - x) * smooth;
        y += (targetY - SCREEN_H / 2.0f - y) * smooth;
        clamp();
    }
    void move(float dx, float dy) {
        x += dx;
        y += dy;
        clamp();
    }

    void begin() {
        end();                    // a repeated begin() must not stack
        C2D_ViewSave(&saved);
        // whole pixels, to avoid shimmering tiles
        C2D_ViewTranslate(-floorf(x), -floorf(y));
        active = true;
    }
    void end() {
        if (active) C2D_ViewRestore(&saved);
        active = false;
    }

    // Convert screen positions (such as touches) to world positions.
    float worldX(float screenX) const { return screenX + floorf(x); }
    float worldY(float screenY) const { return screenY + floorf(y); }

    // Is this world rectangle on screen? Skip drawing it if not.
    bool visible(float left, float top, float w, float h) const {
        return left + w > x && left < x + viewW &&
               top + h > y && top < y + SCREEN_H;
    }

private:
    int viewW;
    float levelW = 0, levelH = 0;
    C3D_Mtx saved;
    bool active = false;

    static float limit(float v, float level, float view) {
        if (level <= 0) return v;
        if (v > level - view) v = level - view;
        return v < 0 ? 0 : v;
    }
    void clamp() {
        x = limit(x, levelW, viewW);
        y = limit(y, levelH, SCREEN_H);
    }
};

const int CHANNELS = 24;

inline ndspWaveBuf* waveBuffers() {
    static ndspWaveBuf bufs[CHANNELS] = {};
    return bufs;
}

// Loads a whole PCM .wav (8 or 16 bit, mono or stereo) into memory.
class Sound {
public:
    // Give a name from the sndSound/ folder, such as "jump.wav" or "song.mp3"
    // (make puts a .wav of it in romfs/soundsmusic/), or a full path like "romfs:/a.wav".
    explicit Sound(const char* path) { loadNamed(path); }
    ~Sound() {
        stop();
        if (data) linearFree(data);
    }
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    bool ok() const { return data != nullptr; }

    // volume is 0 to 1. Returns false if nothing could be played.
    bool play(float volume = 1.0f, bool loop = false) {
        if (!data || !audioReady()) return false;
        for (int ch = 0; ch < CHANNELS; ch++) {
            ndspWaveBuf& buf = waveBuffers()[ch];
            if (buf.status == NDSP_WBUF_QUEUED || buf.status == NDSP_WBUF_PLAYING)
                continue;

            ndspChnReset(ch);
            ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
            ndspChnSetRate(ch, rate);
            ndspChnSetFormat(ch, format);
            float mix[12] = {};
            mix[0] = mix[1] = volume;
            ndspChnSetMix(ch, mix);

            memset(&buf, 0, sizeof(buf));
            buf.data_vaddr = data;
            buf.nsamples = samples;
            buf.looping = loop;
            ndspChnWaveBufAdd(ch, &buf);
            return true;
        }
        return false;   // all channels busy
    }
    bool loop(float volume = 1.0f) { return play(volume, true); }

    // Stops every copy of this sound that is playing.
    void stop() {
        if (!data || !audioReady()) return;
        for (int ch = 0; ch < CHANNELS; ch++) {
            ndspWaveBuf& buf = waveBuffers()[ch];
            if (buf.data_vaddr != data) continue;
            ndspChnReset(ch);
            memset(&buf, 0, sizeof(buf));
        }
    }

private:
    u8* data = nullptr;
    u32 samples = 0;

    void loadNamed(const char* path) {
        if (strchr(path, ':')) return load(path);      // full path, use as is
        const char* name = path + strlen(path);
        while (name > path && name[-1] != '/' && name[-1] != '\\') name--;
        const char* dot = strrchr(name, '.');
        int len = dot ? (int)(dot - name) : (int)strlen(name);
        char out[256];
        snprintf(out, sizeof(out), "romfs:/soundsmusic/%.*s.wav", len, name);
        load(out);
    }
    float rate = 0;
    u16 format = 0;

    void load(const char* path) {
        FILE* f = fopen(path, "rb");
        if (!f) return;

        char riff[12];
        u16 type = 0, channels = 0, bits = 0;
        u32 hz = 0;
        if (fread(riff, 1, 12, f) == 12 && !memcmp(riff, "RIFF", 4) &&
            !memcmp(riff + 8, "WAVE", 4)) {
            char id[4];
            u32 size;
            while (fread(id, 1, 4, f) == 4 && fread(&size, 4, 1, f) == 1) {
                long next = ftell(f) + size + (size & 1);
                if (!memcmp(id, "fmt ", 4) && size >= 16) {
                    u8 h[16];
                    if (fread(h, 1, 16, f) != 16) break;
                    memcpy(&type, h, 2);
                    memcpy(&channels, h + 2, 2);
                    memcpy(&hz, h + 4, 4);
                    memcpy(&bits, h + 14, 2);
                } else if (!memcmp(id, "data", 4)) {
                    bool good = type == 1 && (channels == 1 || channels == 2) &&
                                (bits == 8 || bits == 16) && size > 0;
                    if (good) readSamples(f, size, channels, bits, hz);
                    break;
                }
                if (fseek(f, next, SEEK_SET) != 0) break;
            }
        }
        fclose(f);
    }

    void readSamples(FILE* f, u32 size, u16 channels, u16 bits, u32 hz) {
        data = (u8*)linearAlloc(size);   // the DSP needs linear memory
        if (!data) return;
        if (fread(data, 1, size, f) != size) {
            linearFree(data);
            data = nullptr;
            return;
        }
        if (bits == 8)   // WAV is unsigned, the DSP wants signed
            for (u32 i = 0; i < size; i++) data[i] ^= 0x80;

        samples = size / (channels * bits / 8);
        rate = hz;
        if (bits == 8)
            format = channels == 1 ? NDSP_FORMAT_MONO_PCM8 : NDSP_FORMAT_STEREO_PCM8;
        else
            format = channels == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16;
        DSP_FlushDataCache(data, size);
    }
};

// Reads a .mess file made by mess_editor.py. Pages are separated by '\f'.
class MessFile {
public:
    explicit MessFile(const char* path) {
        FILE* f = fopen(path, "rb");
        if (!f) return;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (n >= 12) data = (char*)malloc(n + 1);
        if (data && fread(data, 1, n, f) == (size_t)n &&
            !memcmp(data, "MESS\1\0\0\0", 8)) {
            size = n;
            data[n] = '\0';
        }
        fclose(f);
    }
    ~MessFile() { free(data); }
    MessFile(const MessFile&) = delete;
    MessFile& operator=(const MessFile&) = delete;

    bool ok() const { return size != 0; }
    int bankCount() const { return count(8); }
    int messageCount(int bank) const { return count(entry(8, bank)); }

    // Returns "" for a missing message.
    const char* get(int bank, int msg) const {
        u32 at = find(bank, msg);
        return at ? data + at + 4 : "";
    }
    int width(int bank, int msg) const  { return half(find(bank, msg), 0); }
    int height(int bank, int msg) const { return half(find(bank, msg), 2); }

    int pageCount(int bank, int msg) const {
        int pages = 1;
        for (const char* p = get(bank, msg); *p; p++)
            if (*p == '\f' && p[1]) pages++;
        return pages;
    }
    // Copies one page (starting at 0) into out, ready for Draw::textWrapped.
    void page(int bank, int msg, int index, char* out, size_t outSize) const {
        if (!outSize) return;
        const char* p = get(bank, msg);
        for (; index > 0 && *p; p++)
            if (*p == '\f') index--;
        size_t n = 0;
        while (p[n] && p[n] != '\f' && n + 1 < outSize) n++;
        memcpy(out, p, n);
        out[n] = '\0';
    }

private:
    char* data = nullptr;
    u32 size = 0;

    u32 word(u32 at) const {
        u32 v = 0;
        if (at + 4 <= size) memcpy(&v, data + at, 4);
        return v;
    }
    int count(u32 table) const {
        if (!table) return 0;
        u32 n = word(table);      // 0 if the table is out of bounds
        return n && n <= (size - table - 4) / 4 ? n : 0;
    }
    // Position of item i in the table, or 0 if invalid.
    u32 entry(u32 table, int i) const {
        if (i < 0 || i >= count(table)) return 0;
        u32 off = word(table + 4 + 4 * i);
        return off < size - table - 4 ? table + 4 + off : 0;
    }
    u32 find(int bank, int msg) const {
        u32 at = entry(entry(8, bank), msg);
        return at && at + 4 < size ? at : 0;
    }
    int half(u32 at, u32 field) const {
        u16 v = 0;
        if (at) memcpy(&v, data + at + field, 2);
        return v;
    }
};

// ---- Clock and timers ------------------------------------------------------

// Short-lived text for the functions below, so you never need your own char
// arrays. Each call uses the next of 8 slots: a result stays valid until 8
// more are made. To keep text longer, copy it (for example with setString).
inline char* scratchText() {
    static char slots[8][64];
    static int next = 0;
    char* slot = slots[next];
    next = (next + 1) % 8;
    slot[0] = '\0';
    return slot;
}

// The console's date and time. Take a new snapshot with DateTime::now().
struct DateTime {
    int year = 1970, month = 1, day = 1;          // month 1-12
    int hour = 0, minute = 0, second = 0;         // 24 hour clock
    int weekday = 4, dayOfYear = 0;               // weekday 0 = Sunday

    static DateTime now() {
        time_t t = time(nullptr);
        DateTime d;
        if (const tm* l = localtime(&t)) {
            d.year = l->tm_year + 1900;
            d.month = l->tm_mon + 1;
            d.day = l->tm_mday;
            d.hour = l->tm_hour;
            d.minute = l->tm_min;
            d.second = l->tm_sec;
            d.weekday = l->tm_wday;
            d.dayOfYear = l->tm_yday;
        }
        return d;
    }
    // strftime codes: "%H:%M:%S", "%I:%M %p", "%A %d %B %Y", "%Y-%m-%d" ...
    void format(char* out, size_t size, const char* fmt) const {
        tm t = {};
        t.tm_year = year - 1900;
        t.tm_mon = month - 1;
        t.tm_mday = day;
        t.tm_hour = hour;
        t.tm_min = minute;
        t.tm_sec = second;
        t.tm_wday = weekday;
        t.tm_yday = dayOfYear;
        if (!strftime(out, size, fmt, &t) && size) out[0] = '\0';
    }
    // Same, returned as text you can use right away.
    const char* text(const char* fmt) const {
        char* out = scratchText();
        format(out, 64, fmt);
        return out;
    }
};

// The current time and date as ready-to-draw text:
//   Draw::text(10, 10, 0.6f, Colors::White, "%s  %s", Clock::time(), Clock::date());
struct Clock {
    static const char* format(const char* fmt) { return DateTime::now().text(fmt); }
    static const char* time()      { return format("%H:%M:%S"); }       // 15:07:09
    static const char* time12()    { return format("%I:%M %p"); }       // 03:07 PM
    static const char* date()      { return format("%A %d %B %Y"); }    // Thursday 10 December 2026
    static const char* shortDate() { return format("%Y-%m-%d"); }       // 2026-12-10
};

// Turns 125.4 into "2:05" (minutes:seconds).
inline void formatSeconds(float seconds, char* out, size_t size) {
    int total = seconds < 0 ? 0 : (int)seconds;
    snprintf(out, size, "%d:%02d", total / 60, total % 60);
}

// Turns 125.4 into "2:05", ready to draw.
inline const char* timeText(float seconds) {
    char* out = scratchText();
    formatSeconds(seconds, out, 64);
    return out;
}

// Counts up. start() and pause() can be repeated; reset() clears it.
class Stopwatch {
public:
    const char* text() const { return timeText(seconds()); }       // "2:05"
    void start() { if (!on) { startTick = svcGetSystemTick(); on = true; } }
    void pause() { if (on) { elapsed += svcGetSystemTick() - startTick; on = false; } }
    void reset() { elapsed = 0; on = false; }
    bool running() const { return on; }
    float seconds() const {
        u64 ticks = elapsed + (on ? svcGetSystemTick() - startTick : 0);
        return (float)((double)ticks / SYSCLOCK_ARM11);
    }

private:
    u64 elapsed = 0, startTick = 0;
    bool on = false;
};

// Counts down from a number of seconds.
class Countdown {
public:
    void start(float seconds) { total = seconds; watch.reset(); watch.start(); begun = true; }
    void pause() { watch.pause(); }
    void resume() { if (begun) watch.start(); }
    float remaining() const {
        if (!begun) return 0;
        float left = total - watch.seconds();
        return left > 0 ? left : 0;
    }
    bool done() const { return begun && remaining() <= 0; }
    const char* text() const { return timeText(remaining() + 0.99f); }   // 10 s shows "0:10"

private:
    Stopwatch watch;
    float total = 0;
    bool begun = false;
};

// ---- Saving ----------------------------------------------------------------

// Saves named values to the SD card in sdmc:/3ds/<gameName>/save.dat.
// The file is plain text, one "key=value" per line. Loaded when created.
class SaveFile {
public:
    static const int MAX_ENTRIES = 64, KEY_SIZE = 32, VALUE_SIZE = 128;

    // root is where the game folder goes; the default is the SD card.
    explicit SaveFile(const char* gameName, const char* root = "sdmc:/3ds/") {
        size_t n = 0;
        for (const char* p = gameName; *p && n < 40; p++)
            name[n++] = (isalnum((unsigned char)*p) || *p == '_' || *p == '-') ? *p : '_';
        name[n] = '\0';
        if (!n) strcpy(name, "game");
        snprintf(folder, sizeof(folder), "%s%s", root, name);
        snprintf(path, sizeof(path), "%s/save.dat", folder);
        load();
    }

    bool existed() const { return loaded; }       // was there a save file?
    bool has(const char* key) const { return find(key) >= 0; }
    int count() const { return used; }

    bool setInt(const char* key, int v) {
        char s[32]; snprintf(s, sizeof(s), "%d", v); return set(key, s);
    }
    bool setFloat(const char* key, float v) {
        char s[32]; snprintf(s, sizeof(s), "%.7g", v); return set(key, s);
    }
    bool setBool(const char* key, bool v) { return set(key, v ? "1" : "0"); }
    bool setString(const char* key, const char* v) { return set(key, v); }

    int getInt(const char* key, int fallback = 0) const {
        int i = find(key);
        if (i < 0) return fallback;
        char* end;
        long v = strtol(items[i].value, &end, 10);
        return end == items[i].value ? fallback : (int)v;
    }
    float getFloat(const char* key, float fallback = 0) const {
        int i = find(key);
        if (i < 0) return fallback;
        char* end;
        double v = strtod(items[i].value, &end);
        return end == items[i].value ? fallback : (float)v;
    }
    bool getBool(const char* key, bool fallback = false) const {
        int i = find(key);
        if (i < 0) return fallback;
        return !strcmp(items[i].value, "1") || !strcasecmp(items[i].value, "true");
    }
    const char* getString(const char* key, const char* fallback = "") const {
        int i = find(key);
        return i < 0 ? fallback : items[i].value;
    }

    void remove(const char* key) {
        int i = find(key);
        if (i >= 0) items[i] = items[--used];
    }
    void clear() { used = 0; }

    // Writes everything to the SD card. Returns false if that failed.
    bool commit() {
        mkdir(folder, 0777);                      // fine if it already exists
        char tmp[300];
        snprintf(tmp, sizeof(tmp), "%s.tmp", path);
        FILE* f = fopen(tmp, "wb");
        if (!f) return false;
        bool good = fputs("# lib3DS save v1\n", f) >= 0;
        for (int i = 0; i < used && good; i++)
            good = fprintf(f, "%s=%s\n", items[i].key, items[i].value) >= 0;
        good = fclose(f) == 0 && good;
        if (!good) { remove_file(tmp); return false; }
        remove_file(path);
        if (rename(tmp, path) != 0) return false;
        loaded = true;
        return true;
    }
    // Deletes the save file and forgets all values.
    void erase() { clear(); remove_file(path); loaded = false; }

private:
    struct Item { char key[KEY_SIZE]; char value[VALUE_SIZE]; };
    Item items[MAX_ENTRIES];
    int used = 0;
    bool loaded = false;
    char name[48], folder[200], path[220];

    static void remove_file(const char* p) { ::remove(p); }

    // Keys are shortened and cleaned the same way when saving and looking up.
    static size_t cleanKey(const char* key, char* k) {
        size_t n = 0;
        for (; key[n] && n < KEY_SIZE - 1; n++)
            k[n] = (key[n] == '=' || key[n] == '\n' || key[n] == '\r') ? '_' : key[n];
        k[n] = '\0';
        return n;
    }
    int find(const char* key) const {
        char k[KEY_SIZE];
        if (!cleanKey(key, k)) return -1;
        for (int i = 0; i < used; i++)
            if (!strcmp(items[i].key, k)) return i;
        return -1;
    }
    bool set(const char* key, const char* value) {
        char k[KEY_SIZE];
        if (!cleanKey(key, k)) return false;
        int i = find(k);
        if (i < 0) {
            if (used >= MAX_ENTRIES) return false;
            i = used++;
            strcpy(items[i].key, k);
        }
        size_t m = 0;
        for (; value[m] && m < VALUE_SIZE - 1; m++)
            items[i].value[m] = (value[m] == '\n' || value[m] == '\r') ? ' ' : value[m];
        items[i].value[m] = '\0';
        return true;
    }
    void load() {
        FILE* f = fopen(path, "rb");
        if (!f) return;
        loaded = true;
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (!strchr(line, '\n') && !feof(f)) {   // too long: skip the rest of it
                int c;
                while ((c = fgetc(f)) != EOF && c != '\n') {}
                continue;
            }
            line[strcspn(line, "\r\n")] = '\0';
            char* eq = strchr(line, '=');
            if (line[0] == '#' || !eq) continue;
            *eq = '\0';
            set(line, eq + 1);
        }
        fclose(f);
    }
};

} // namespace lib3DS
