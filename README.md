# rd03e-c6-host

ESP32-C6 host firmware for the Ai-Thinker **Rd-03E** 24 GHz radar module.

**Phase 1 (this repo): a transparent UART↔USB serial bridge** between a PC and
the Rd-03E's J2 UART, so the module's Ai-Thinker protocol can be driven from the
host while the full on-C6 application (radar config + report parsing) is built
out. Reuses [`fughilli/embedded`](https://github.com/fughilli/embedded) for the
ESP32-C6 Arduino toolchain, platform, `firmware_binary` packager and esptool
flash rule (same pattern as `fughilli/tentacle_lamp`).

## Wiring — ESP32-C6 ↔ Rd-03E (J2)

J2 logic is 3.3 V TTL (VCC is 5 V); the C6 is 3.3 V, so **no level shifter** —
share GND and feed the module 5 V.

| Rd-03E J2 | Direction | ESP32-C6 pin | Role |
|-----------|-----------|--------------|------|
| **OT1** (module UART TX) | module → C6 | **GPIO5** | UART1 RX |
| **RX** (module UART RX)  | C6 → module | **GPIO4** | UART1 TX |
| **OT2** (digital detection) | module → C6 | **GPIO6** | GPIO input (→ onboard LED) |
| **VCC** | — | **5V / VBUS** | 5 V to module |
| **GND** | — | **GND** | common ground |

GPIO4/5/6 are plain, always-available C6 IOs — clear of the strapping pins
(GPIO8 = boot-log / onboard RGB LED, GPIO9 = BOOT, GPIO15), the USB-Serial-JTAG
pins (GPIO12/13, the PC link), and the SPI-flash pins (GPIO24–30). The module's
UART is **256000 8N1** by default (`kModuleBaud` in `bridge.cpp`).

The bridge is byte-transparent; OT2 is mirrored only to the onboard LED (a
presence indicator), never injected into the data stream.

## Build & flash

```sh
bazel build //:esp32c6                          # -> bazel-bin/esp32c6.bin
bazel run   //:flash -- --port /dev/ttyACM0     # esptool flash over USB
```

`Serial` is the C6's USB CDC (to the PC); `Serial1` is UART1 (to the module). If
your arduino-esp32 build maps `Serial` to UART0 instead of USB CDC, flip the
USB-CDC-on-boot config (or swap the roles of `Serial`/`Serial1`).

## Next (phase 2+)

Move the Ai-Thinker protocol onto the C6: parse report frames
(`F4 F3 F2 F1 … F8 F7 F6 F5`), send config frames (`FD FC FB FA … 04 03 02 01`),
and expose a cleaner host API — reusing the protocol/register work in
`rd03e-reverse` (`docs/re/`, `firmware/src/protocol.rs`).

## Layout

```
bridge.cpp     the serial-bridge firmware (Arduino setup()/loop())
BUILD.bazel    cc_binary -> firmware_binary(esp32c6) -> esptool_flash
MODULE.bazel   reuses @firmware (fughilli/embedded) for the C6 toolchain
```
