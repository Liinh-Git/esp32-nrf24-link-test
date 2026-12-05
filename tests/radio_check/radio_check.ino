#include <SPI.h>
#include <RF24.h>

// Chọn board trong Arduino IDE và đối chiếu WIRING.md trước khi cấp nguồn.
#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Select a classic ESP32 board and verify the wiring."
#endif
constexpr int ce = 4, csn = 16, sck = 18, miso = 19, mosi = 23;
RF24 radio(ce, csn, 4000000);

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
  Serial.printf("[RF24] Plus variant: %s\n", radio.isPVariant() ? "YES" : "NO");
  radio.printPrettyDetails();
}

void loop() {
  Serial.printf("[RF24] Hardware check: %s\n", radio.isChipConnected() ? "PASS" : "FAIL");
  delay(2000);
}
