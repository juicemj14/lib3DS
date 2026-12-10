2D 3DS games  
in simple C++

[Getting started](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#start)[Examples](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#examples)[Cool things you can do](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#cool)[App](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#app)[Buttons, stick and touch](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#input)[Gyroscope](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#gyro)[Colors and shapes](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#draw)[Text and fonts](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#text)[Sprites](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#sprites)[Camera and scrolling](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#camera)[Clock and timers](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#clock)[Saving your game](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#save)[Sound](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#sound)[Message files](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#mess)[Limits and troubleshooting](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#limits)[The making of lib3DS](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#story)[My notes](chrome-extension://kcbaglhfgbkjdnpeokaamjjkddempipm/offscreen/offscreen.html#notes)

## Getting started

This tutorial takes you from nothing installed to a lib3DS program running in an emulator or on a console. Allow about half an hour.

### 1\. Install the tools

Install **devkitPro** from devkitpro.org and select the 3DS development tools when asked. This provides the compiler, libctru, citro2d, citro3d, `tex3ds` (images) and `mkbcfnt` (fonts). On Windows the default folder is `C:\devkitPro`.

### 2\. Create the project

Copy the template folder `C:\devkitPro\examples\3ds\templates\application` somewhere you like, then:

1.  Replace its `Makefile` with the lib3DS one. If you prefer to keep yours, set `LIBS := -lcitro2d -lcitro3d -lctru -lm`.
2.  Delete `source/main.c`.
3.  Put `lib3DS.hpp` in `source/`.
4.  Create `source/main.cpp` with the program below.

```cpp
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;                       // create first, only once
    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        app.top(Colors::Blue);
        Draw::text(20, 20, 0.7f, Colors::White, "Hello");
        app.bottom();
        app.show();                // once per loop
    }
}
```

### Optional: install lib3DS once

Copy `lib3DS.hpp` into `C:\devkitPro\portlibs\3ds\include\`, the folder meant for add-on libraries, and every project can use angle brackets with no copy in `source/`:

```cpp
#include <lib3DS.hpp>
```

The lib3DS Makefile already searches that folder. In another Makefile, change `LIBDIRS := $(CTRULIB)` to `LIBDIRS := $(DEVKITPRO)/portlibs/3ds $(CTRULIB)`. The tradeoff is that your project no longer contains everything it needs, so anyone else building it must install the header too. (`C:\devkitPro\libctru\include\` also works without a Makefile change, but a libctru update or reinstall could remove the file.)

### 3\. Build

Open PowerShell in the project folder and run:

```go
make
```

You should end with `built ... application.3dsx`. If you have an old build, run `make clean` first.

### 4\. Run it

-   **Emulator:** open `application.3dsx` in an emulator such as Azahar.
-   **Console:** copy it to the `/3ds/` folder on the SD card and start it from the Homebrew Launcher.
-   **Over Wi-Fi:** press Y in the launcher, then run `3dslink application.3dsx`.

### 5\. Adding files

| `gfx/` | Images. A lone `.png` becomes a `.t3x` automatically (`block.png` gives `block.t3x`). Or use a `.t3s` list for several images in one sheet, or a ready-made `.t3x`. All end up in `romfs/gfx/`. |
|---------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `fonts/` | TrueType fonts. Load by name, e.g. `Font font("myfont.ttf");`. |
| `sndSound/` | Sounds and music as `.wav` or `.mp3`. Load by name: `Sound jump("jump.wav");`. They end up in `romfs/soundsmusic/`. |
| `romfs/` | Anything else the game loads: `.mess` dialogue and ready-made `.bcfnt` fonts. |
| `build/, romfs/gfx/, romfs/ttfbcfnt/, romfs/soundsmusic/` | Made by `make` and deleted by `make clean`. Don't keep your own files there. |

A `.t3s` file is text. A `.t3x` is the converted binary that `make` or `tex3ds` produces. They are not interchangeable, and renaming one doesn't convert it.

```scss
--atlas -f rgba8888 -z auto
myimage.png
```

### 6\. When something goes wrong

| No rule to make target main.c | Old build files remember a deleted file. Run `make clean`, then `make`. |
|------------------------------------------------|-----------------------------------------------------------------------------------------------------------|
| undefined reference to C2D_ or C3D_ | Add `-lcitro2d -lcitro3d` before `-lctru` in `LIBS`. |
| Multiple inputs only supported with atlas mode | The first line of your `.t3s` must be exactly `--atlas -f rgba8888 -z auto`. |
| Image or sound not found at run time | Run `romfs_check.cpp`. It shows whether RomFS is mounted and lists the files inside `romfs:/` and `romfs:/gfx`. |
| Files you added are ignored | Check the extension (a hidden `.txt` is common) and that they are in the folder listed above, then rebuild. |

### Included demos

| `main.cpp` | Circle, stick, gyro, touch, sound, font. |
|-------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `touch_demo.cpp` | Touch readout, drawing, a button and a draggable box. |
| `clock_save_demo.cpp` | Date and time, stopwatch, countdown and a saved score. |
| `puzzle_demo.cpp` | Block Pop: a drag-and-drop puzzle game. Connect 6 or more blocks to pop them. Uses a recolored block image, a custom font, sounds, music and a saved best score. |
| `gcf_demo.cpp` | GCF calculator with a touch keypad. |
| `scroll_demo.cpp` | An image scrolling from the top screen to the bottom. |
| `romfs_check.cpp` | Diagnostic for RomFS and file placement. |
| `mess_editor.py` | Editor for `.mess` dialogue files. |

Use one demo at a time: `source/` can only contain one file with `main()`.

## Examples

Each example is a complete program: copy it into `source/main.cpp` and run `make`. They have been checked against the library headers; try them on your console or emulator.

### Move a circle

No files needed.

```cpp
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    float x = 200, y = 120;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        x += app.stickX() * 3;
        y += app.stickY() * 3;

        app.top(Colors::Blue);
        Draw::circle(x, y, 15, Colors::Yellow);
        Draw::text(8, 8, 0.5f, Colors::White, "x=%d y=%d", (int)x, (int)y);

        app.bottom();
        app.show();
    }
}
```

### Paint with the stylus

No files needed. Touch the bottom screen; X clears.

```cpp
#include "lib3DS.hpp"
using namespace lib3DS;

struct Dot { short x, y; };

int main() {
    App app;
    static Dot dots[1500];
    int count = 0;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::X)) count = 0;
        if (app.held(Key::Touch) && count < 1500)
            dots[count++] = { (short)app.touchX(), (short)app.touchY() };

        app.top();
        Draw::text(20, 20, 0.6f, Colors::White, "Draw below. X clears. Dots: %d", count);

        app.bottom(Colors::Gray);
        for (int i = 0; i < count; i++)
            Draw::circle(dots[i].x, dots[i].y, 3, Colors::Green);
        app.show();
    }
}
```

### A scrolling platformer

No files needed. Circle Pad moves, A jumps. The camera follows and stops at the level edges.

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    GameCamera camera;
    camera.setBounds(1600, SCREEN_H);          // level is 1600 pixels wide

    const float SIZE = 24, GROUND = 200;
    float x = 100, y = 100, vy = 0;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();

        x += app.stickX() * 3;
        if (x < 0) x = 0;
        if (x > 1600 - SIZE) x = 1600 - SIZE;

        vy += 0.5f;                            // gravity
        y += vy;
        bool onGround = y + SIZE >= GROUND;
        if (onGround) { y = GROUND - SIZE; vy = 0; }
        if (onGround && app.pressed(Key::A)) vy = -9;

        camera.follow(x + SIZE / 2, y + SIZE / 2, 0.15f);

        app.top(Colors::Blue);
        camera.begin();                        // world drawing
        Draw::rect(0, GROUND, 1600, 40, Colors::Green);
        for (int i = 1; i < 16; i++)
            if (camera.visible(i * 100, GROUND - 30, 20, 30))
                Draw::rect(i * 100, GROUND - 30, 20, 30, Colors::Gray);
        Draw::rect(x, y, SIZE, SIZE, Colors::Yellow);
        camera.end();
        Draw::text(8, 8, 0.5f, Colors::White, "A: jump");   // HUD

        app.bottom();
        app.show();
    }
}
```

### A spinning sprite

Needs romfs/gfx/roly.t3x (your own image). A flips it, Up and Down resize it.

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    SpriteSheet sheet("romfs:/gfx/roly.t3x");
    Sprite hero(sheet, 0);
    hero.x = 200;
    hero.y = 120;
    hero.scale = 0.5f;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::A)) hero.flipX = !hero.flipX;
        if (app.held(Key::Up)) hero.scale += 0.01f;
        if (app.held(Key::Down) && hero.scale > 0.1f) hero.scale -= 0.01f;
        hero.angle += 2;

        app.top(Colors::Blue);
        if (sheet.ok()) hero.draw();
        else Draw::text(20, 20, 0.6f, Colors::Yellow, "roly.t3x not found");
        app.bottom();
        app.show();
    }
}
```

### Dialogue from a .mess file

Needs romfs/dialogue.mess made with mess\_editor.py. A shows the next page.

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    MessFile mess("romfs:/dialogue.mess");
    char line[1024];
    int page = 0;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::A) && page + 1 < mess.pageCount(0, 0)) page++;

        mess.page(0, 0, page, line, sizeof(line));   // bank 0, message 0

        app.top(Colors::Black);
        if (mess.ok())
            Draw::textWrapped(20, 20, 0.6f, Colors::White, TOP_W - 40, line);
        else
            Draw::text(20, 20, 0.6f, Colors::Yellow, "dialogue.mess not found");
        app.bottom();
        Draw::text(20, 20, 0.5f, Colors::Gray, "Page %d of %d. A: next",
                   page + 1, mess.pageCount(0, 0));
        app.show();
    }
}
```

### Tilt to move

No files needed. Hold the console still while it calibrates. Y re-centers. If an axis feels backwards, flip its sign.

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    app.enableGyro();
    float x = 200, y = 120;

    app.top();
    Draw::text(110, 110, 0.6f, Colors::White, "Hold 3DS steady...");
    app.show();
    app.calibrateGyro();

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::Y)) { x = 200; y = 120; }

        x += app.gyroRoll() / 15;
        y += app.gyroPitch() / 15;
        if (x < 10) x = 10;
        if (x > TOP_W - 10) x = TOP_W - 10;
        if (y < 10) y = 10;
        if (y > SCREEN_H - 10) y = SCREEN_H - 10;

        app.top(Colors::Black);
        Draw::circle(x, y, 10, Colors::Red);
        app.bottom();
        app.show();
    }
}
```

### A tiny soundboard

Needs a.wav, b.wav and x.wav in sndSound/ (short ones). A, B and X play them.

```scss
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    Sound a("a.wav"), b("b.wav"), x("x.wav");

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::A)) a.play();
        if (app.pressed(Key::B)) b.play(0.5f);       // half volume
        if (app.pressed(Key::X)) x.play();

        app.top(Colors::Black);
        Draw::text(20, 20, 0.6f, Colors::White, "A, B, X: play sounds");
        if (!app.soundOk())
            Draw::text(20, 50, 0.5f, Colors::Yellow, "No audio: dspfirm.cdc missing?");
        app.bottom();
        app.show();
    }
}
```

## Cool things you can do

Short recipes. Each one is a complete program, and each uses only features from this page.

### Parallax: far things scroll slower

```cpp
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    GameCamera camera, far;
    camera.setBounds(1600, SCREEN_H);
    float x = 200;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        x += app.stickX() * 4;
        camera.follow(x, 120);
        far.x = camera.x * 0.4f;          // moves at 40% of the speed

        app.top(Colors::Blue);
        far.begin();
        for (int i = 0; i < 12; i++)
            Draw::circle(i * 120, 160, 70, Color(40, 90, 200));
        far.end();
        camera.begin();
        Draw::rect(0, 200, 1600, 40, Colors::Green);
        Draw::rect(x - 10, 176, 20, 24, Colors::Yellow);
        camera.end();
        app.bottom();
        app.show();
    }
}
```

### Fade to black

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    int fade = 0;                          // 0 clear, 255 black

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.held(Key::A) && fade < 255) fade += 5;
        if (app.held(Key::B) && fade > 0) fade -= 5;

        app.top(Colors::Blue);
        Draw::text(20, 20, 0.7f, Colors::White, "Hold A to fade, B to return");
        Draw::rect(0, 0, TOP_W, SCREEN_H, Color(0, 0, 0, fade));   // overlay
        app.bottom();
        app.show();
    }
}
```

### Screen shake

```php
#include "lib3DS.hpp"
using namespace lib3DS;

int main() {
    App app;
    GameCamera camera;
    float shake = 0;

    while (app.running()) {
        if (app.pressed(Key::Start)) app.quit();
        if (app.pressed(Key::A)) shake = 8;
        camera.x = (rand() % 100 - 50) / 50.0f * shake;   // reset each frame
        camera.y = (rand() % 100 - 50) / 50.0f * shake;
        if (shake > 0) shake -= 0.4f;

        app.top(Colors::Blue);
        camera.begin();
        Draw::rect(150, 80, 100, 80, Colors::Red);
        camera.end();
        Draw::text(8, 8, 0.5f, Colors::White, "A: shake");
        app.bottom();
        app.show();
    }
}
```

### More ideas

-   **Falling across both screens:** treat the screens as one tall world, as `scroll_demo.cpp` does.
-   **Tilt maze:** use the gyro example, add walls, and stop the ball with `Sprite::touches`.
-   **Visual novel:** a background sprite, `textWrapped` dialogue from a `.mess` file, and a button to advance.
-   **Touch buttons:** copy the keypad from `gcf_demo.cpp` for menus and level pickers.
-   **Soundboard or music player:** loop one `Sound` and trigger others on the buttons.
-   **Map editor:** paint tiles with the stylus on the bottom screen while a `GameCamera` previews the level on top.

## App

| `running()` | Loop condition. Reads input. |
|---------------------------|-----------------------------------------------------|
| `quit()` | Ends the loop. |
| `top(color), bottom(color)` | Select and clear a screen. Color defaults to black. |
| `show()` | Displays the frame. |
| `soundOk()` | False if audio could not start. |

## Buttons, stick and touch

| `pressed(key)` | True on the frame the key goes down. |
|--------------------|----------------------------------------------|
| `held(key)` | True while down. |
| `released(key)` | True on the frame it comes up. |
| `touchX(), touchY()` | Bottom screen position; 0 when not touching. |
| `stickX(), stickY()` | Circle Pad, −1 to 1. Up is negative Y. |

These are `App` methods. Keys are in `Key::`: `A B X Y L R Start Select Touch Up Down Left Right`. The four directions cover the D-pad and Circle Pad.

## Gyroscope

| `enableGyro()` | Turns it on; false on failure. |
|------------------------------------|----------------------------------------------------|
| `disableGyro()` | Turns it off. |
| `calibrateGyro()` | Blocks about half a second. Console must be still. |
| `gyroPitch(), gyroYaw(), gyroRoll()` | Rotation speed in degrees per second. |

```php
app.enableGyro();
app.top();
Draw::text(110, 110, 0.6f, Colors::White, "Hold 3DS steady...");
app.show();
app.calibrateGyro();
// in the loop:
angle += app.gyroRoll() / 60.0f;          // assumes 60 FPS
if (app.pressed(Key::Y)) angle = 0;       // drift reset
```

Axis directions have not been tested on hardware. Flip a sign if motion feels reversed.

## Colors and shapes

`Color(r, g, b, a)` takes 0 to 255; alpha is optional. `Color()` is fully transparent. Named colors in `Colors::`: `White Black Gray Red Green Blue Yellow`.

| `Draw::rect(x, y, w, h, color)` | Filled rectangle. |
|-----------------------------------------------|--------------------------------|
| `Draw::circle(x, y, radius, color)` | Filled circle. |
| `Draw::line(x1, y1, x2, y2, color, thick)` | Line; thickness defaults to 1. |
| `Draw::triangle(x1, y1, x2, y2, x3, y3, color)` | Filled triangle. |

## Text and fonts

| `Draw::text(x, y, size, color, fmt, ...)` | printf-style, up to 1023 bytes. |
|-----------------------------------------------------|------------------------------------------------|
| `Draw::textRaw(x, y, size, color, str)` | Draws the string as is. |
| `Draw::textWrapped(x, y, size, color, maxWidth, str)` | Wraps between words. |
| `Font(path), ok()` | Loads a .bcfnt; falls back to the system font. |

Pass a `Font` as an extra first argument to any of the three. Use `textRaw` or `textWrapped` for loaded text, so a `%` is not read as a format code.

Shortcut: put a `.ttf` in `fonts/` and run `make`. It is converted into `romfs/ttfbcfnt/`, which `make clean` deletes. This needs the project’s updated Makefile. Use lowercase `.ttf` and no spaces in the filename.

```scss
Font font("myfont.ttf");
```

## Sprites

| `SpriteSheet(path)` | Loads a .t3x. Also ok(), count(). |
|-----------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `Sprite(sheet, index)` | One image from a sheet. |
| `x, y` | Center of the sprite. |
| `scale, angle, flipX` | Size, degrees, mirror. |
| `setImage(sheet, index)` | Change frame. |
| `width(), height()` | Scaled size. |
| `setTint(color, blend, mode)` | Recolor the sprite. By default the image's shape is drawn in one flat color, so one red block image can become any color. The color's alpha makes it see-through. `TintMode::Multiply` multiplies instead. |
| `clearTint()` | Back to the normal image. |
| `draw()` | Draw on the current screen. |
| `touches(other)` | Box overlap, ignores rotation. |

Keep a sheet alive as long as any sprite uses it.

## Camera and scrolling

| `GameCamera(viewWidth)` | Defaults to TOP_W; use BOTTOM_W for the bottom screen. |
|---------------------------|------------------------------------------------------|
| `x, y` | World position of the top-left corner. |
| `setBounds(levelW, levelH)` | Stop at level edges. |
| `follow(x, y, smooth)` | Center on a target. |
| `move(dx, dy)` | Scroll by an amount. |
| `begin(), end()` | Draw the world between them, the HUD after. |
| `worldX(sx), worldY(sy)` | Screen to world position. |
| `visible(x, y, w, h)` | Is a rectangle on screen? |

## Clock and timers

These return text you can draw straight away, so you never need your own `char` arrays.

| `Clock::time()` | Time as `15:07:09`. Also `Clock::time12()` for `03:07 PM`. |
|----------------------------|-------------------------------------------------------------------------------|
| `Clock::date()` | Date as `Thursday 10 December 2026`. Also `Clock::shortDate()` for `2026-12-10`. |
| `Clock::format(fmt)` | Your own layout from `strftime` codes, such as `"%H:%M"` or `"%d %B"`. |
| `Stopwatch` | `start()`, `pause()`, `reset()`, `running()`, `seconds()`, `text()` (as `2:05`). |
| `Countdown` | `start(seconds)`, `pause()`, `resume()`, `remaining()`, `done()`, `text()`. |
| `timeText(seconds)` | Turns 125.4 into `2:05`. |
| `app.deltaTime(), app.fps()` | Seconds the last frame took (at most 0.25), and a smoothed frames per second. |

```php
Draw::text(10, 10, 0.6f, Colors::White, "%s  %s", Clock::time(), Clock::date());

Stopwatch session;  session.start();
Countdown bonus;    bonus.start(30);
Draw::text(10, 40, 0.6f, Colors::White, "Played %s, bonus %s",
           session.text(), bonus.text());

x += 120 * app.deltaTime();        // 120 pixels per second at any frame rate
if (bonus.done()) { /* time's up */ }
```

The text is kept in 8 shared slots, so up to 8 results can be used together, as in the example. To keep text longer, copy it, for example with `save.setString("when", Clock::time())`. For full control, `DateTime::now()` gives numbers (`year month day hour minute second weekday dayOfYear`) and `dt.format(out, size, fmt)` fills your own array. The clock shows the time set on the console. The date, time and timers have only been tested on a desktop.

## Saving your game

| `SaveFile(gameName)` | Loads `sdmc:/3ds/gameName/save.dat` if it exists. Letters, digits, `_` and `-` are kept in the name; anything else becomes `_`. |
|--------------------------------------|-----------------------------------------------------------------------------------------------------------------------|
| `setInt, setFloat, setBool, setString` | `(key, value)`. Return false if the key is empty or the file is full. |
| `getInt, getFloat, getBool, getString` | `(key, fallback)`. The fallback is returned when the key is missing. |
| `has(key), remove(key), clear()` | Look up or delete values in memory. |
| `commit()` | Writes the file to the SD card. Returns false on failure. |
| `existed()` | Was there a save file when the game started? |
| `erase()` | Deletes the save file and forgets everything. |

```cpp
SaveFile save("mygame");
int level = save.getInt("level", 1);       // 1 on a first run

save.setInt("level", level + 1);
save.setString("name", "Ana");
if (!save.commit()) { /* show "could not save" */ }
```

Nothing is written until you call `commit()`, so save at safe moments: a checkpoint, a menu, or when quitting. The file is plain text, one `key=value` per line, so you can open and edit it on a computer. Limits: 64 values, keys up to 31 characters, values up to 127; longer ones are shortened. Values can’t hold line breaks. A damaged line is skipped without stopping the rest from loading. RomFS is read-only, so saves go to the SD card. This has been tested on a desktop; check it on your console or emulator.

## Sound

| `Sound(name), ok()` | A file from `sndSound/`, such as `"jump.wav"` or `"song.mp3"`. |
|--------------------|----------------------------------------------------------|
| `play(volume, loop)` | Volume 0 to 1. False if it cannot play. |
| `loop(volume)` | Play repeatedly. |
| `stop()` | Stops all copies of this sound. |

Put your `.wav` and `.mp3` files in a `sndSound` folder next to the Makefile. `make` copies the `.wav` files, and converts the `.mp3` files into `.wav`, in `romfs/soundsmusic/`. Use lowercase extensions and no spaces in names. If a `.wav` and an `.mp3` share a name, the `.mp3` is used.

```scss
Sound jump("jump.wav");
Sound music("song.mp3");   // loaded from its converted .wav
music.loop(0.6f);
```

Converting `.mp3` needs [ffmpeg](https://ffmpeg.org/) installed on your PC. By default it makes mono 22050 Hz files to save memory; change `FFMPEGFLAGS` in the Makefile for better quality (for example `-ar 32000 -ac 2`). The 3DS plays the converted files, not mp3 itself. A full path like `"romfs:/a.wav"` still works.

Audio needs `sdmc:/3ds/dspfirm.cdc`. Sounds load fully into memory, so keep music short.

## Message files

Create `.mess` files with `python mess_editor.py`. Messages are grouped in banks and numbered from 0. Type `{page}` for a page break.

| `MessFile(path), ok()` | Loads a file. |
|--------------------------------------|-----------------------------------------|
| `bankCount(), messageCount(bank)` | Sizes. |
| `get(bank, msg)` | Whole string, or "" if missing. |
| `pageCount(bank, msg)` | Number of pages. |
| `page(bank, msg, index, out, outSize)` | Copies one page. |
| `width(bank, msg), height(bank, msg)` | Stored box values; not applied for you. |

```scss
MessFile mess("romfs:/dialogue.mess");
char line[1024];
mess.page(0, 0, 0, line, sizeof(line));
Draw::textWrapped(10, 10, 0.5f, Colors::White, BOTTOM_W - 20, line);
```

The file is little-endian: an 8-byte `MESS` header, a bank offset table, then a message offset table per bank. Each message is two 16-bit box values and a null-terminated UTF-8 string, padded to 4 bytes.

## Limits and troubleshooting

| `4096 glyphs` | Per frame, both screens. Extra text is not drawn. |
|------------------------|---------------------------------------------------------------------|
| `8192 objects` | Per frame: glyphs, sprites and shapes. |
| `64 saved values` | Keys up to 31 characters, values up to 127. |
| `24 channels` | Sounds playing at once. |
| `No sound` | Check soundOk() and the DSP firmware. |
| `Undefined C2D_ or C3D_` | Add -lcitro2d -lcitro3d before -lctru in LIBS. |
| `No rule to make main.c` | Old build files: run make clean, then make. |
| `Save failed` | Check that the SD card is writable and that `commit()` returned true. |
| `ffmpeg not found` | Install ffmpeg to use .mp3 files, or convert them to .wav yourself. |
| `Missing files` | Check ok(), ROMFS and the romfs:/ path. |

2D only: stereoscopic 3D is not supported. An application using lib3DS has been built with devkitARM; test its features on a 3DS or emulator.

## The making of lib3DS

### The brief

It began with one request: make 3DS development easier on the eye, something like C with classes. citro2d could already draw, but a program first had to start the graphics system, set up render targets and remember to shut it all down. The answer was a single header in which one object, `App`, took on that work. Shapes, text, input and sprites followed.

### Finding a voice

The first version was silent and spoke only in the system font. Custom fonts were a small step. Sound was a larger one, because it lives outside citro2d. The new `Sound` class read WAV files itself and handed them to the console’s audio processor, sharing 24 channels.

### Room to talk

Dialogue exposed the early limits. A review proposed a bigger text buffer, longer strings and word wrapping. The source code revealed a catch: every letter also counted against a limit on drawn objects. Raising the text buffer alone would not have been enough, so both limits grew.

### The message file

Then came a binary file of English messages from Mario Party 6. Inside were tables within tables: 75 banks holding 3,535 messages. Its layout inspired a new format, `.mess`, with UTF-8 text, a Python editor to write it and a C++ reader to play it back. Some of the original control codes remain educated guesses.

### A name and a second look

The working namespace, `ez`, became `lib3DS`. A line-by-line review followed, raising possible bugs. Not all held up: the feared arithmetic underflow could not occur. The review still led to sturdier code, and the message reader came through 100,000 damaged or truncated test files on a desktop computer.

### Motion and touch

The header took the project’s name, `lib3DS.hpp`, and gained gyroscope controls. Calibration brought its own lesson: show “Hold 3DS steady” before pausing to measure. A touch demo came next, with drawing, a button and a box to drag.

### The moment of truth

Until now, the code had only been checked on a desktop computer. Then came the real Makefile. It was missing the citro2d and citro3d libraries, and it tucked converted sprites inside the program instead of the RomFS. With those fixed, the first reported obstacle was a build still looking for an old `main.c`. Soon the terminal showed a different story: `main.cpp`, linking, and a finished `application.3dsx`. The reaction: “holy crap!”

### Still to be filmed

A successful build is not yet a successful run. Sound through real speakers, a stylus on a real screen and a console tilted in someone’s hands are the next scenes to capture.

## My notes

Write your own notes for the story here. They are kept in this browser while you type. To keep them inside the file itself, or to send them to Claude, press _Save page with notes_ and use the downloaded copy.
