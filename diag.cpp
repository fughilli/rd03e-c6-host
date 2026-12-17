// Rd-03E frame parser for the ESP32-C6.
//
// This firmware build's UART output (256000 8N1, idle high) is NOT the standard
// Ai-Thinker F4F3F2F1 report. It is a 7-byte frame at ~20 Hz:
//     55 55 AA AA 02 <lo> <hi>      value16 = lo | (hi<<8)
// The 16-bit value is the measurement (scene-dependent; ~distance). This parser
// syncs on the header and prints one clean text line per frame so it can be
// captured and plotted.
//
//   OT1 (module UART TX / J2 pin 3) -> GPIO5 (C6 UART1 RX)
//   OT2 -> GPIO6
#include <Arduino.h>

#include "libs/board/board.h"

namespace {
constexpr int kPinUartTx = 4;
constexpr int kPinUartRx = 5;
constexpr int kPinOt2 = 6;
constexpr uint32_t kModuleBaud = 256000;
}  // namespace

static uint8_t h2 = 0, h1 = 0;  // previous two bytes (header shift register)
static int need = 0;            // bytes of payload still to collect (2=lo,1=hi)
static uint16_t val = 0;
static uint32_t frame_no = 0;

void setup() {
  board_setup();
  Serial.begin(115200);
  Serial1.begin(kModuleBaud, SERIAL_8N1, kPinUartRx, kPinUartTx);
  pinMode(kPinOt2, INPUT);
  delay(300);
  Serial.println();
  Serial.println("RD03E-FRAMES  cols: F <frame> T <ms> V <value16> O <ot2>");
}

void loop() {
  while (Serial1.available()) {
    uint8_t b = (uint8_t)Serial1.read();
    if (need == 2) {
      val = b;
      need = 1;
    } else if (need == 1) {
      val |= (uint16_t)b << 8;
      need = 0;
      frame_no++;
      Serial.printf("F %lu T %lu V %u O %d\n", (unsigned long)frame_no,
                    (unsigned long)millis(), (unsigned)val, digitalRead(kPinOt2));
    } else {
      if (h2 == 0xAA && h1 == 0xAA && b == 0x02) need = 2;
      h2 = h1;
      h1 = b;
    }
  }
  board_set_led(digitalRead(kPinOt2) != 0);
}
