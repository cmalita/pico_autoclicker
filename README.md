# Pico 2 W Autoclicker

A hardware autoclicker for the **Raspberry Pi Pico 2 W** that presents itself as a **Logitech USB Optical Mouse** to the host system. Once plugged in, it waits 10 seconds and then sends randomized left-click events every 5–15 seconds — indefinitely, with no software running on the host.

Built on the [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) and [TinyUSB](https://github.com/hathach/tinyusb).

---

## How It Works

| Phase | Duration | Description |
|---|---|---|
| Boot delay | 10 s | Waits after USB enumeration before any clicking |
| Click down | 50 ms | Sends left-button-down HID report |
| Click up | 50 ms | Sends left-button-up HID report |
| Wait | 5–15 s (random) | Waits a random interval before the next click |

The device enumerates as **Logitech USB Optical Mouse** (VID `0x046D` / PID `0xC077`), so it appears as a standard mouse on Windows, Linux, and macOS without any driver installation.

The onboard LED blinks to indicate USB state:
- **250 ms** — not mounted
- **1000 ms** — mounted and active
- **2500 ms** — suspended

---

## Hardware

- Raspberry Pi Pico 2 W (RP2350)

No additional components required — just a USB cable.

---

## Prerequisites

| Tool | Version |
|---|---|
| [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) | 2.2.0 |
| [picotool](https://github.com/raspberrypi/picotool) | 2.2.0-a4 |
| ARM GNU Toolchain | 14.2 Rel1 |
| CMake | 3.13+ |

The easiest way to get all of these is to install the **[Raspberry Pi Pico VS Code Extension](https://marketplace.visualstudio.com/items?itemName=raspberry-pi.raspberry-pi-pico)**, which manages the SDK and toolchain automatically.

---

## Build

### Using VS Code (recommended)

1. Open the folder in VS Code with the Pico extension installed.
2. The extension detects `CMakeLists.txt` and configures the project automatically.
3. Press **Ctrl+Shift+B** (or use the Pico extension's **Build** button) to compile.
4. The `.uf2` file will be in the `build/` directory.

### Command line

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

> On Windows with the Pico extension, use the Developer PowerShell or the Ninja generator instead of `make`.

---

## Flash

1. Hold the **BOOTSEL** button on the Pico 2 W.
2. Plug it into your computer via USB.
3. Release BOOTSEL — the Pico mounts as a USB drive called `RP2350`.
4. Copy `build/dev_hid_composite.uf2` onto the drive.
5. The Pico reboots automatically and starts acting as a mouse.

---

## Project Structure

```
.
├── main.c              # Autoclicker state machine and TinyUSB callbacks
├── usb_descriptors.c   # USB / HID descriptors (Logitech mouse identity)
├── usb_descriptors.h   # Report ID definitions
├── tusb_config.h       # TinyUSB configuration
├── CMakeLists.txt      # Build system
└── pico_sdk_import.cmake
```

---

## Configuration

All timing constants are defined at the top of [main.c](main.c):

```c
#define BOOT_DELAY_MS          10000u   // delay after plug-in (ms)
#define CLICK_INTERVAL_MIN_MS  5000u    // minimum wait between clicks (ms)
#define CLICK_INTERVAL_MAX_MS  15000u   // maximum wait between clicks (ms)
#define CLICK_DOWN_MS          50       // button-down hold time (ms)
#define CLICK_UP_MS            50       // button-up hold time (ms)
```

---

## License

See [LICENSE.TXT](LICENSE.TXT).
