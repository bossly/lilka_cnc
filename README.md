Кастомна прошивка для консолі Лілка https://github.com/lilka-dev щоб керувати CNC на базі GRBL прошивок.

Дана прошивка дозволяє:
- [X] ручне керування по X, Y, Z осям ✅
- [X] відкриття файлу з sdcard та запуск 
- [X] попередній перегляд траєкторії та обведення рамки (frame)
- [X] статус GRBL контроллера та відображення помилки
- [X] зупинка, пауза та відновлення роботи

https://github.com/user-attachments/assets/90e4e536-eb7d-4d8d-a38f-3d12e8221f3c

## Інтерфейс

Кнопки: **B** — вибрати / відкрити, **A** — назад. Знімки зроблені в емуляторі Лілки.

| | |
| - | - |
| <img src="assets/screenshots/home.png" width="280" alt="Головний екран"> | <img src="assets/screenshots/jog.png" width="280" alt="Ручне керування"> |
| **Головний екран**<br>←/→ — вибір плитки, B або Select — відкрити | **Ручне керування**<br>хрестовина — X/Y, C/D — Z+/Z−, Select — крок 10 мм / 0.1 мм, A — назад |
| <img src="assets/screenshots/sd.png" width="280" alt="Файли на SD-карті"> | <img src="assets/screenshots/preview.png" width="280" alt="Перегляд файлу"> |
| **Файли на SD-карті**<br>↑/↓ — вибір, B — відкрити теку або перегляд файлу, Start — запустити, A — назад | **Перегляд файлу**<br>траєкторія (різання — помаранчевим, холості переходи — сірим), розмір, кількість рядків, орієнтовний час. B — обвести рамку, A — назад |
| <img src="assets/screenshots/program.png" width="280" alt="Виконання програми"> | |
| **Виконання програми**<br>Start — почати / продовжити, B — пауза, D — зупинити | |

## Підключення

Маючи grbl плату підключити до пінів

Якщо плата використовує більше ніж 3.3v потрібно використовувати перетворювач логічних рівнів (наприклад https://arduino.ua/prod1141-two-channel-iic-i2c-logic-level-converter ~16грн)

| Лілка v2 | Grbl board |
| - | - | 
| 3v3  | не підключати, якщо Лілка має своє живлення через usb або батарею |
| RX | TX |
| TX | RX |
| GND | GND |
| ![Connection diagram](assets/lilka-wire.jpeg) | ![Connection diagram](assets/arudino-uno-cncshield.jpeg) |

> Тестую на **Arduino Uno** з прошивкою https://github.com/grbl/grbl (не працює з Arduino nano, чомусь uart не може працювати поза usb)

## Запустити

Завантажити .bin та .elf на карту, та запускати напряму з карти

## Використовується

Використовується бібліотека https://github.com/shah253kt/ESP32-GRBL-Parser
