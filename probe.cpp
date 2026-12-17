// Rd-03E command probe for the ESP32-C6.
//
// The default UART stream from this module is a terse 7-byte frame
//     55 55 AA AA 02 <lo> <hi>   (NOT the documented F4 F3 F2 F1 report)
// and it does not track the scene. The RE (docs/re/) shows the GD32 firmware
// has a command parser (header FD FC FB FA, LE len <55, cmd, footer 04 03 02 01)
// and the standard F4 F3 F2 F1 report is gated on a frame-ready flag. This probe
// TRANSMITS the documented Ai-Thinker handshake on GPIO4 (module RX) and dumps
// every RX byte as hex so we can see whether commanding changes the output /
// produces an ACK.
//
//   OT1 (module UART TX) -> GPIO5 (C6 UART1 RX)
//   RX  (module UART RX) -> GPIO4 (C6 UART1 TX)
//   OT2                  -> GPIO6
#include <Arduino.h>

#include "libs/board/board.h"

namespace {
constexpr int kPinUartTx = 4;  // -> module RX
constexpr int kPinUartRx = 5;  // <- module OT1/TX
constexpr int kPinOt2 = 6;
constexpr uint32_t kModuleBaud = 256000;

// Standard Ai-Thinker config frames.
const uint8_t kEnableConfig[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00,
                                 0xFF, 0x00, 0x01, 0x00, 0x04, 0x03,
                                 0x02, 0x01};
const uint8_t kReadVersion[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                                0xA0, 0x00, 0x04, 0x03, 0x02, 0x01};
const uint8_t kEndConfig[] = {0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00,
                              0xFE, 0x00, 0x04, 0x03, 0x02, 0x01};
}  // namespace

static void dumpTx(const char* name, const uint8_t* p, size_t n) {
  Serial.printf("\n--- TX %s [", name);
  for (size_t i = 0; i < n; i++) Serial.printf("%02X ", p[i]);
  Serial.printf("] @T%lu\n", (unsigned long)millis());
}

static void sendCmd(const char* name, const uint8_t* p, size_t n) {
  dumpTx(name, p, n);
  Serial1.write(p, n);
  Serial1.flush();
}

// Print whatever has arrived as "RX T<ms> <hex...>" lines, <=24 bytes/line.
static void drainRx() {
  static uint32_t last = 0;
  int avail = Serial1.available();
  if (!avail) return;
  Serial.printf("RX T%lu O%d:", (unsigned long)millis(), digitalRead(kPinOt2));
  int col = 0;
  while (Serial1.available()) {
    uint8_t b = (uint8_t)Serial1.read();
    Serial.printf(" %02X", b);
    if (++col >= 24) {
      Serial.printf("\n       :");
      col = 0;
    }
  }
  Serial.println();
  (void)last;
}

static int phase = 0;
static uint32_t t0 = 0;

void setup() {
  board_setup();
  Serial.begin(115200);
  Serial1.begin(kModuleBaud, SERIAL_8N1, kPinUartRx, kPinUartTx);
  pinMode(kPinOt2, INPUT);
  delay(300);
  Serial.println();
  Serial.println("RD03E-PROBE: handshake test. Phases: idle -> enable -> version -> end -> idle, looping.");
  t0 = millis();
}

void loop() {
  drainRx();
  board_set_led(digitalRead(kPinOt2) != 0);

  uint32_t dt = millis() - t0;
  // One pass of the handshake every ~16 s, then repeat.
  if (phase == 0 && dt > 3000) {
    sendCmd("ENABLE_CONFIG", kEnableConfig, sizeof(kEnableConfig));
    phase = 1;
  } else if (phase == 1 && dt > 7000) {
    sendCmd("READ_VERSION", kReadVersion, sizeof(kReadVersion));
    phase = 2;
  } else if (phase == 2 && dt > 11000) {
    sendCmd("END_CONFIG", kEndConfig, sizeof(kEndConfig));
    phase = 3;
  } else if (phase == 3 && dt > 15000) {
    Serial.println("--- cycle complete, repeating ---");
    phase = 0;
    t0 = millis();
  }
}
