#include <Arduino.h>
#include <HardwareSerial.h>

#define LEFT_RADAR_RX_PIN 11
#define LEFT_RADAR_TX_PIN 4

HardwareSerial SerialLeftRadar(2);

const uint8_t FRAME_START[] = {0xF4, 0xF3, 0xF2, 0xF1};
const uint8_t FRAME_END[]   = {0xF8, 0xF7, 0xF6, 0xF5};

uint8_t buf[256];
int bufLen = 0;
bool inFrame = false;

void processFrame(uint8_t* payload, int len) {
  if (len < 2) return;

  uint8_t count = payload[0];
  if (count == 0 || count > 3) return;

  for (int i = 0; i < count; i++) {
    int offset = 2 + i * 5;
    if (offset + 5 > len) break;

    int8_t  angle    = (int8_t)(payload[offset] - 0x80);
    uint8_t distance = payload[offset + 1];
    uint8_t dir      = payload[offset + 2];
    uint8_t speed    = payload[offset + 3];
    uint8_t snr      = payload[offset + 4];

    if (distance == 0) continue;
    if (snr < 10) continue;

    Serial.println("*** TARGET SPOTTED ***");
    Serial.print("  Distance : "); Serial.print(distance); Serial.println("m");
    Serial.print("  Angle    : "); Serial.print(angle);    Serial.println(" deg");
    Serial.print("  Speed    : "); Serial.print(speed / 100.0, 2);
    Serial.println(dir == 0x01 ? " m/s (approaching)" : " m/s (moving away)");
    Serial.print("  SNR      : "); Serial.println(snr);
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  Serial.println("HLK-LD2451 Ready - Waiting for targets...");
  SerialLeftRadar.begin(115200, SERIAL_8N1, LEFT_RADAR_RX_PIN, LEFT_RADAR_TX_PIN);
}

void loop() {
  yield();  // feeds the ESP32 watchdog

  while (SerialLeftRadar.available()) {
    uint8_t b = SerialLeftRadar.read();
    buf[bufLen++] = b;

    if (bufLen >= 256) {
      bufLen = 0;
      inFrame = false;
    }

    if (!inFrame) {
      if (bufLen >= 4 && memcmp(buf + bufLen - 4, FRAME_START, 4) == 0) {
        inFrame = true;
        bufLen = 0;
      }
    } else {
      if (bufLen >= 4 && memcmp(buf + bufLen - 4, FRAME_END, 4) == 0) {
        int payloadLen = bufLen - 4;
        if (payloadLen > 2) {
          processFrame(buf + 2, payloadLen - 2);
        }
        bufLen = 0;
        inFrame = false;
      }
    }
  }
}
