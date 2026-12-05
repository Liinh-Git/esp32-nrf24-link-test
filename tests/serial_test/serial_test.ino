void setup() {
  Serial.begin(115200);
  delay(800);
}

void loop() {
  static unsigned long count = 0;
  Serial.printf("[ESP32] Boot OK | chip=%s | count=%lu\n", ESP.getChipModel(), count++);
  delay(1000);
}
