# Đấu dây ESP32 Dev Module với nRF24L01+

Đối chiếu từng nhãn GPIO trên board thực với cấu hình trong sketch. Một số module có PSRAM dùng GPIO16 nội bộ. Nếu chân này đã được sử dụng, chọn GPIO trống phù hợp rồi cập nhật CSN trong sketch trên board tương ứng.

| Nhãn module RF | ESP32 cổ điển có các GPIO tương ứng | A thực tế | B thực tế |
|---|---|---|---|
| VCC | 3,3 V ổn áp | ___ | ___ |
| GND | GND chung | ___ | ___ |
| CE | GPIO4 | ___ | ___ |
| CSN (CS) | GPIO16 | ___ | ___ |
| SCK | GPIO18 | ___ | ___ |
| MOSI | GPIO23 | ___ | ___ |
| MISO | GPIO19 | ___ | ___ |
| IRQ | Để trống | ___ | ___ |

Rút USB và ngắt nguồn ngoài khi đấu lại dây. Đọc đúng nhãn và chiều header của chính module PA/LNA. Lắp anten trước khi cấp nguồn. Dùng dây nguồn ngắn và nguồn 3,3 V đáp ứng dòng đỉnh ghi trong datasheet module. Có thể đặt tụ 10–47 µF sát VCC/GND, đúng cực. Nếu dùng bộ ổn áp riêng, nối chung GND với ESP32 và cấp VCC radio từ một nguồn duy nhất. Chân VCC của module trần chỉ nhận 3,3 V. Thử trên bàn với RF24_PA_MIN và hai anten cách nhau khoảng 1 m.

Thứ tự tham số trong sketch là SCK, MISO, MOSI, CSN. [SPI của Espressif](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/spi.html) · [RF24 và nguồn PA/LNA](https://nrf24.github.io/RF24/md_COMMON__ISSUES.html)

