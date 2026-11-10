// Rd-03E <-> PC transparent serial bridge on an ESP32-C6.
//
// Phase 1 of the C6 radar host: pass bytes straight between the PC (over the
// C6's USB) and the Rd-03E's J2 UART, so existing Ai-Thinker host tools / the
// documented protocol can drive the module while the full on-C6 application
// (config + report parsing) is built out. The module's OT2 "detection" line is
// mirrored to the onboard LED as a presence indicator — it is NOT injected into
// the data stream, so the binary protocol stays intact.
//
// Wiring (Rd-03E J2, 3V3 TTL; VCC is 5V — no level shifter needed):
//   OT1 (module UART TX) -> GPIO5  (C6 UART1 RX)
//   RX  (module UART RX) <- GPIO4  (C6 UART1 TX)
//   OT2 (detection out)  -> GPIO6  (C6 input)
//   VCC -> 5V/VBUS,  GND -> GND (common)
//
// The Arduino core (via //libs/board) provides the entry point that calls
// setup()/loop(); `Serial` is the C6's USB CDC (to the PC), `Serial1` is UART1
// (to the module).
#include <Arduino.h>

#include "libs/board/board.h"

namespace {
constexpr int kPinUartTx = 4;        // -> module RX
constexpr int kPinUartRx = 5;        // <- module OT1 (UART TX)
constexpr int kPinOt2 = 6;           // <- module OT2 (digital detection)
constexpr uint32_t kModuleBaud = 256000;  // Rd-03E default UART baud, 8N1
constexpr size_t kChunk = 256;       // bytes moved per direction per loop pass
}  // namespace

void setup() {
  board_setup();               // onboard LED (presence indicator)
  Serial.begin(115200);        // USB CDC to the PC (baud nominal on native USB)
  Serial1.begin(kModuleBaud, SERIAL_8N1, kPinUartRx, kPinUartTx);
  pinMode(kPinOt2, INPUT);
}

void loop() {
  uint8_t buf[kChunk];

  // PC -> module (config commands, etc.)
  size_t n = 0;
  while (Serial.available() && n < sizeof(buf)) buf[n++] = (uint8_t)Serial.read();
  if (n) Serial1.write(buf, n);

  // module -> PC (reports / data)
  n = 0;
  while (Serial1.available() && n < sizeof(buf)) buf[n++] = (uint8_t)Serial1.read();
  if (n) Serial.write(buf, n);

  // Mirror presence to the LED only (keeps the data stream byte-transparent).
  board_set_led(digitalRead(kPinOt2) != 0);
}
