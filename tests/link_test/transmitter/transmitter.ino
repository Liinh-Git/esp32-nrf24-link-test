#include <SPI.h>
#include <RF24.h>

// Chọn board trong Arduino IDE và đối chiếu WIRING.md trước khi cấp nguồn.
#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Select a classic ESP32 board and verify the wiring."
#endif
constexpr int ce = 4, csn = 16, sck = 18, miso = 19, mosi = 23;
RF24 radio(ce, csn, 4000000);
#include <esp_system.h>

constexpr uint8_t address[6] = "LNK01";
struct Packet {
  uint32_t session;
  uint32_t sequence;
};
static_assert(sizeof(Packet) == 8, "Unexpected packet layout");
uint32_t session;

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
  Serial.println("[TX] Configuring link");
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
  Serial.println("[TX] Configured; entering TX mode");
  session = esp_random();
  radio.stopListening(address);
  Serial.println("[TX] Ready");
}

void loop() {
  static uint32_t sent = 0, acked = 0;
  Packet packet{};
  packet.session = session;
  packet.sequence = ++sent;
  if (sent == 1) Serial.println("[TX] Sending first packet");
  radio.clearStatusFlags();
  bool queued = radio.startWrite(&packet, sizeof(packet), false);
  uint32_t started = millis();
  uint8_t flags = 0;
  while (queued && millis() - started < 100) {
    flags = radio.update();
    if (flags & (RF24_TX_DS | RF24_TX_DF)) break;
    delay(1);
  }
  bool ok = queued && (flags & (RF24_TX_DS | RF24_TX_DF)) == RF24_TX_DS;
  if (!ok) {
    radio.flush_tx();
    if (!queued || !(flags & (RF24_TX_DS | RF24_TX_DF)) || flags == 0xff) {
      Serial.printf("[RF24] TX status unavailable: queued=%u status=0x%02X; check CE, SPI and 3V3\n",
                    queued, flags);
    }
  }
  if (ok) ++acked;
  Serial.printf("[TX] seq=%lu ack=%s\n", (unsigned long)sent, ok ? "OK" : "FAIL");
  Serial.printf("[STATS] sent=%lu acked=%lu failed=%lu success=%.2f%%\n",
                (unsigned long)sent, (unsigned long)acked, (unsigned long)(sent - acked),
                sent ? 100.0 * acked / sent : 0.0);
  delay(500);
}
