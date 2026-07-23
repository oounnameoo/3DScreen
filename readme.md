# PlatformIO ESP32-S3 Build Troubleshooting — `esp32-hal-periman.h` Not Found

## Symptom

Build fails with:

```
fatal error: esp32-hal-periman.h: No such file or directory
 #include "esp32-hal-periman.h"
          ^~~~~~~~~~~~~~~~~~~~~
compilation terminated.
*** [.pio/build/esp32-s3-devkitc-1/src/main.cpp.o] Error 1
```

Triggered from `Arduino_ESP32SPI.h` inside the `GFX Library for Arduino` dependency.

Also present (non-fatal, but worth fixing): repeated LVGL warning:

```
note: #pragma message: Possible failure to include lv_conf.h, please read the comment in this file if you get errors
```

## Root Cause

`esp32-hal-periman.h` is part of the Arduino-ESP32 core's peripheral manager and only
exists in **core 2.0.9+**. If PlatformIO resolves/caches an older
`framework-arduinoespressif32` package, this header won't exist, regardless of what
version is pinned in `platformio.ini`.

## Current `platformio.ini`

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32@^6.9.0
board = esp32-s3-devkitc-1
framework = arduino
board_build.arduino.memory_type = qio_opi
build_flags =
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_CDC_ON_BOOT=1
    -DLV_CONF_INCLUDE_SIMPLE
    -Iinclude
lib_deps =
    lvgl/lvgl @ ^8.3.11
    moononournation/GFX Library for Arduino @ ^1.4.7
    bblanchon/ArduinoJson @ ^7.0.4
    links2004/WebSockets @ ^2.4.1
monitor_speed = 115200
upload_speed = 921600
```

This pin is correct — the problem is that the build isn't actually resolving against it,
most likely due to a stale cache or a nonstandard PlatformIO core directory.

## Diagnostic Steps (run these and share output)

```bash
# 1. What PlatformIO thinks is installed
pio pkg list

# 2. Where PlatformIO's package cache actually lives (may not be ~/.platformio!)
pio system info | grep -i "core dir"

# 3. Whether the framework package folder exists at all
find ~/.platformio/packages -maxdepth 1 -iname "*arduino*"

# 4. Whether the header exists anywhere in the installed framework
find ~/.platformio/packages/framework-arduinoespressif32 -name "esp32-hal-periman.h" 2>/dev/null

# 5. Full verbose build log, to see which framework version is actually resolved
pio run -v 2>&1 | tee build_log.txt
```

**Key thing to check:** if `pio system info` reports a core dir other than
`~/.platformio` (e.g. `~/.pio`), all previous `rm -rf ~/.platformio/...` purge
commands would have silently done nothing, since they targeted the wrong path —
this would fully explain why the header is still missing after a "reinstall."

## Fix — Full Manual Purge and Reinstall

Once the correct core directory is confirmed, purge every cached copy of the
framework directly (don't rely on `pio pkg uninstall`, which can leave orphaned
package folders behind):

```bash
# Adjust path if your real core dir differs from ~/.platformio
rm -rf ~/.platformio/packages/framework-arduinoespressif32*
rm -rf ~/.platformio/packages/tool-esptoolpy*
rm -rf ~/.platformio/platforms/espressif32*
rm -rf ~/.platformio/.cache

# Remove project-local build state
rm -rf .pio

# Force a fresh install matching the pinned platform version
pio run
```

Then verify the header actually landed on disk before recompiling the project:

```bash
find ~/.platformio/packages/framework-arduinoespressif32 -name "esp32-hal-periman.h"
```

- If this returns a path → the fix worked, rebuild should get past this error.
- If this returns nothing → not a caching issue; check registry connectivity /
  proxy / firewall preventing the correct package from downloading, and share
  the fresh `pio run -v` output.

## Secondary Issue — `lv_conf.h` Not Found

`LV_CONF_INCLUDE_SIMPLE` requires `lv_conf.h` to be reachable as a plain include
(not `.pio/libdeps/...`). Place it in the project's `include/` folder:

```bash
mkdir -p include
curl -o include/lv_conf.h https://raw.githubusercontent.com/lvgl/lvgl/release/v8.3/lv_conf_template.h
```

Edit the file: change the top-level `#if 0` to `#if 1` (the template ships disabled
by default), and set at minimum:

```c
#define LV_COLOR_DEPTH 16
#define LV_MEM_SIZE (128U * 1024U)   // bump if allocation errors appear later; PSRAM available
```

`build_flags` already includes `-Iinclude`, so once `lv_conf.h` exists there the
warning should disappear on the next build.

## Status

- [ ] Confirm real PlatformIO core dir via `pio system info`
- [ ] Purge framework packages from the correct path
- [ ] Fresh `pio run`, confirm `esp32-hal-periman.h` exists on disk
- [ ] Add `include/lv_conf.h` from template, enable it, rebuild