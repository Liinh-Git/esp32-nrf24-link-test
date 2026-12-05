# Thử liên kết ESP32 ↔ nRF24L01+ trên bàn

## Máy B — clone và chạy RX

1. Mở PowerShell và chạy `git clone https://github.com/Liinh-Git/esp32-nrf24-link-test.git Drone`.
2. Trong Arduino IDE, mở `Drone/tests/link_test/receiver/receiver.ino`. Lần đầu, cài **esp32 by Espressif Systems 3.3.12** trong Boards Manager và **RF24 by TMRh20 1.6.2** trong Library Manager.
3. Đối chiếu [sơ đồ dây](WIRING.md). Chọn **ESP32 Dev Module** cho board ESP32 cổ điển và chọn **COM của máy B**. Nhấn **Verify → Upload**, mở **Serial Monitor** ở **115200 baud**.

RX in `[LINK] Waiting`. Khi máy A chạy `tests/link_test/transmitter/transmitter.ino`, RX sẽ in `[LINK] Connected` và `[RX] seq=…`. Hai máy chỉ cần radio để truyền dữ liệu.

## Các sketch kiểm thử

| Bước | Máy A mở | Máy B mở | Điều cần quan sát |
|---|---|---|---|
| 1 · USB | tests/serial_test/serial_test.ino | Cùng sketch | Chip và bộ đếm tăng mỗi giây trên cả hai máy |
| 2 · SPI | tests/radio_check/radio_check.ino | Cùng sketch | Initialization PASS, Chip detected YES, Plus variant YES cho nRF24L01+, Hardware check PASS định kỳ |
| 3 · Liên kết | tests/link_test/transmitter/transmitter.ino | tests/link_test/receiver/receiver.ino | Khởi động RX trước. A in seq và ack, B in cùng seq và received |
| 4 · Đổi chiều | tests/link_test/receiver/receiver.ino | tests/link_test/transmitter/transmitter.ino | A đọc sequence do B phát |
| 5 · Joystick giả lập | transmitter/transmitter.ino | receiver/receiver.ino | RX hiển thị throttle=0, armed=0 và ba trục thay đổi theo seq |

## Đọc log và thử ngắt kết nối

TX gửi khoảng hai lần mỗi giây. `ack=OK` cho biết chip phát nhận ACK phần cứng. Kiểm tra `[RX] seq=…` trên máy kia để xác nhận ứng dụng đã đọc payload. ACK bị thất lạc cũng có thể làm TX báo FAIL dù RX đã nhận. Hai bộ đếm có thể khác nhau.

- Giữ nguyên hai board trong ít nhất 100 lần gửi (khoảng 50 giây). Ghi seq đầu/cuối, số lần gửi, ACK, số nhận và gap trong cùng khoảng đo. Thống kê TX tính từ lúc khởi động.
- Rút nguồn RX. TX tiếp tục tăng seq, failed tăng. Cấp lại nguồn RX, mở lại monitor nếu COM đã đổi. RX vừa khởi động in Connected ở gói đầu, TX tự có ACK trở lại.
- Giữ RX chạy, ngắt nguồn TX ít nhất 2 giây. RX in Signal lost một lần. Cấp lại TX, RX in Reconnected và nhận ra phiên mới. Nút reset TX cũng tạo phiên mới dù khoảng nghỉ có thể ngắn hơn ngưỡng mất tín hiệu.
- RX nhận diện trùng khi seq bằng seq trước, báo số thiếu khi seq nhảy trong cùng phiên. Gói đầu của một phiên là mốc ban đầu. Ghi lại log của hai máy trong cùng khoảng đo.

## Cấu hình hai đầu

Địa chỉ 5 byte LNK01 cho link test, SIM01 cho joystick. Cả hai dùng channel 76 (2476 MHz), 1 Mbps, CRC 16 bit, Auto ACK, 5 lần thử lại với khoảng cách 1,5 ms, payload cố định. Link test gửi session và sequence 32 bit (8 byte). Gói joystick 20 byte gồm cùng hai trường đó, throttle uint16, yaw/pitch/roll int16, armed uint8 và 3 byte đệm đặt 0. Hai ESP32 dùng little-endian. RX chỉ in dữ liệu. Với gói mô phỏng, yaw = seq % 21 − 10, pitch = −yaw, roll = yaw / 2 lấy phần nguyên về 0.

## Khi gặp lỗi

| Hiện tượng | Phép thử phân biệt |
|---|---|
| Có đèn nguồn, không thấy thiết bị USB | Tháo radio, thử cáp dữ liệu đã kiểm chứng và cổng USB trực tiếp. Xem Device Manager trước/sau khi cắm. |
| Windows thấy thiết bị lạ | Xem Hardware IDs và mã lỗi trong Properties. Đối chiếu VID/PID với chip USB thật trước khi chọn driver CP210x, CH340, CH9102 hay driver tương ứng. |
| COM lúc có lúc mất | Ghi thời điểm, COM, Hardware IDs và trạng thái khi đứng yên, sau reset, sau khi tháo radio. Thử đổi riêng cáp rồi cổng USB. Board USB native có thể đổi COM lúc vào bootloader. |
| COM vẫn hiện nhưng Access denied / port busy | Đóng monitor ở cửa sổ IDE thứ hai hoặc terminal đang giữ cổng rồi thử upload lại. |
| Upload báo sai chip hoặc chạy sai sketch | So lại board, COM trên đúng máy và dòng chip từ serial_test. |
| Dừng tại Connecting | Kiểm tra COM và cáp trước. Với board có BOOT/EN, giữ BOOT khi bắt đầu kết nối, nhấn nhả EN rồi thả BOOT khi bắt đầu ghi. Làm theo hướng dẫn đúng model. |
| Serial tốt, radio.begin hoặc chip check FAIL | Ngắt nguồn, kiểm lại CSN, MISO/MOSI, SCK, GND, VCC và đúng bảng GPIO. Thử từng module trên cùng bộ dây đã biết hoạt động. |
| SPI lúc đạt lúc lỗi, ACK chập chờn | Kiểm tra nguồn 3,3 V tại chân radio khi phát, tụ sát module, anten và độ chắc của dây. |
| SPI đạt nhưng không truyền được | Kiểm lại CE, vai trò, đúng cặp sketch, address, channel, data rate, CRC và kích thước payload. Đối chiếu đồng thời cả hai log. |

Trên mỗi máy có thể liệt kê cổng mà không mở Serial Monitor bằng PowerShell:

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
Get-PnpDevice -PresentOnly -Class Ports
Get-CimInstance Win32_SerialPort | Select-Object DeviceID,Name,PNPDeviceID
```

Nguồn tham khảo: [GettingStarted ở commit đã clone](https://github.com/nRF24/RF24/tree/2e31ea27868004a503f9cdb12795256f59b5850c/examples/GettingStarted), [API RF24](https://nrf24.github.io/RF24/). Ví dụ chính thức chọn vai trò lúc chạy. Sketch ở đây cố định từng vai trò, khởi tạo SPI với GPIO tường minh rồi gọi radio.begin(&SPI).
