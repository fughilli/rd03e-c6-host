// Rd-03E listen-only capture for the ESP32-C6.
//
// Pure receiver: never transmits, so the module stays in its free-running
// report mode and the data stream is continuous (the probe firmware entered
// config mode every 16 s, which suppresses reporting and left 8 s gaps).
//
// Parses the real 7-byte frame  55 55 AA AA <type> <lo> <hi>  on-device,
// handling BOTH type bytes (01 and 02), and prints one clean line per frame:
//     F <n> T <ms> Y <type> V <value16> O <ot2>
//
//   OT1 (module UART TX) -> GPIO5 (C6 UART1 RX)
//   OT2                  -> GPIO6
#include <Arduino.h>

#include "libs/board/board.h"

namespace {
constexpr int kPinUartTx = 4;
constexpr int kPinUartRx = 5;
constexpr int kPinOt2 = 6;
constexpr uint32_t kModuleBaud = 256000;
}  // namespace

// Header shift register for "55 55 AA AA", then 3 payload bytes.
static uint8_t s0=0,s1=0,s2=0,s3=0;
static int need=0;            // payload bytes still to collect
static uint8_t typ=0, lo=0;
static uint32_t frame_no=0;

void setup() {
  board_setup();
  Serial.begin(115200);
  Serial1.begin(kModuleBaud, SERIAL_8N1, kPinUartRx, kPinUartTx);
  pinMode(kPinOt2, INPUT);
  delay(300);
  Serial.println();
  Serial.println("RD03E-LISTEN  cols: F <n> T <ms> Y <type> V <value16> O <ot2>");
}

void loop() {
  while (Serial1.available()) {
    uint8_t b = (uint8_t)Serial1.read();
    if (need==3) { typ=b; need=2; }
    else if (need==2) { lo=b; need=1; }
    else if (need==1) {
      uint16_t val = lo | ((uint16_t)b<<8);
      need=0; frame_no++;
      Serial.printf("F %lu T %lu Y %u V %u O %d\n",
                    (unsigned long)frame_no,(unsigned long)millis(),
                    (unsigned)typ,(unsigned)val,digitalRead(kPinOt2));
    } else {
      // slide window; trigger on 55 55 AA AA
      s0=s1; s1=s2; s2=s3; s3=b;
      if (s0==0x55 && s1==0x55 && s2==0xAA && s3==0xAA) { need=3; s0=s1=s2=s3=0; }
    }
  }
  board_set_led(digitalRead(kPinOt2)!=0);
}
