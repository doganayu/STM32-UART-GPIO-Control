ITU Rover Takımı - Gömülü Yazılım Ödevi

Kodu STM32CubeIDE üzerinden HAL kütüphanesini kullanarak yazdım.

Kart: NUCLEO-F446RE
UART: USART2, 115200 8N1 (PA2 TX, PA3 RX)
Çıkışlar: OUT1 = PA5 (LD2), OUT2 = PA6

Komut 2 karakterden oluşur, 1. karakter OUT1'i, 2. karakter OUT2'yi kontrol eder.
0 = LOW, 1 = HIGH, 2 = TOGGLE
Örnek: "11" iki pin HIGH, "21" OUT1 toggle, OUT2 HIGH
