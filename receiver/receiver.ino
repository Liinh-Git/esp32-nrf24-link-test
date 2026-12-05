#include <SPI.h>
#include <RF24.h>

// Chọn board trong Arduino IDE và đối chiếu WIRING.md trước khi cấp nguồn.
#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Select a classic ESP32 board and verify the wiring."
#endif
constexpr int ce = 4, csn = 16, sck = 18, miso = 19, mosi = 23;
RF24 radio(ce, csn, 4000000);

constexpr uint8_t address[6] = "SIM01";
struct Packet {
  uint32_t session;
  uint32_t sequence;
  uint16_t throttle;
  int16_t yaw, pitch, roll;
  uint8_t armed;
  uint8_t reserved[3];
};
static_assert(sizeof(Packet) == 20, "Unexpected packet layout");

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("[ESP32] Boot OK");
  SPI.begin(sck, miso, mosi, csn);
  Serial.println("[SPI] Initialized");
  bool ready = radio.begin(&SPI);
  Serial.printf("[RF24] Initialization: %s\n", ready ? "PASS" : "FAIL");
  bool detected = ready && radio.isChipConnected();
  Serial.printf("[RF24] Chip detected: %s\n", detected ? "YES" : "NO");
  if (!detected) {
    while (true) {
      Serial.println("[RF24] Hardware check: FAIL - check 3V3, GND, SPI and CSN");
      delay(3000);
    }
  }
  radio.setAddressWidth(5);
  radio.setChannel(76);
  radio.setPALevel(RF24_PA_MIN);
  radio.setCRCLength(RF24_CRC_16);
  radio.setAutoAck(true);
  radio.setRetries(5, 5);
  radio.disableDynamicPayloads();
  radio.setPayloadSize(sizeof(Packet));
  if (!radio.setDataRate(RF24_1MBPS)) {
    Serial.println("[RF24] Data rate: FAIL");
    while (true) delay(1000);
  }
  radio.openReadingPipe(1, address);
  radio.startListening();
  Serial.println("[LINK] Waiting");
}

void loop() {
  static bool seen = false, lost = false;
  static uint32_t lastTime, lastSession, lastSequence, received;
  if (seen && !lost && millis() - lastTime >= 2000) {
    lost = true;
    Serial.println("[LINK] Signal lost");
  }
  while (radio.available()) {
    Packet packet;
    radio.read(&packet, sizeof(packet));
    if (!seen) Serial.println("[LINK] Connected");
    if (lost) Serial.println("[LINK] Reconnected");
    if (seen && packet.session != lastSession) {
      Serial.println("[RX] TX reset (new session)");
    } else if (seen) {
      uint32_t delta = packet.sequence - lastSequence;
      if (delta == 0) Serial.println("[RX] Duplicate");
      if (delta > 1) Serial.printf("[RX] Sequence gap: %lu\n", (unsigned long)(delta - 1));
    }
    lastSession = packet.session;
    lastSequence = packet.sequence;
    lastTime = millis();
    seen = true;
    lost = false;
    Serial.printf("[RX] seq=%lu received=%lu\n", (unsigned long)packet.sequence,
                  (unsigned long)++received);
    Serial.printf("throttle=%u yaw=%d pitch=%d roll=%d armed=%u\n",
                  packet.throttle, packet.yaw, packet.pitch, packet.roll, packet.armed);
  }
}
