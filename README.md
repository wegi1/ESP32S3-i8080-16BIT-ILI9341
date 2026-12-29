# ESP32-S3 + ILI9341 (16-bit Intel 8080) with Hardware V-Sync & XPT2046 Touch

High-performance bare-metal style graphics engine for **ESP32-S3 (N16R8)** driving an **ILI9341 240×320 TFT LCD** over a **16-bit parallel Intel 8080 bus** using GDMA, Octal PSRAM framebuffer, tear-free hardware V-Sync (`Get Scanline 0x45`), and calibrated resistive touch (**XPT2046**).

## Key Features
- **16-bit Parallel i8080 @ 16 MHz (32 MB/s):** Full 240×320 RGB565 frame (153.6 KB) transferred via GDMA in **~4.8 ms**.
- **Tear-Free Hardware V-Sync (62.5 Hz):** Reads the ILI9341 internal scanline counter (`0x45`) via direct GPIO register switching on `D0..D7` and `RD` to synchronize frame flushes with the vertical blanking interval.
- **Zero-Overhead 2D/3D Graphics Engine (`gfx`):** Fast Bresenham lines, circles, filled primitives, 13 retro 2D demos, and a real-time 512-dot 3D vector ball.
- **XPT2046 Resistive Touch + NVS Calibration:** Hardware SPI touch driver with median filtering, Carlos Vidales 3-point affine calibration matrix (64-bit integer math), and persistent storage in ESP32 NVS.
- **Built-in Touch Paint App:** Interactive drawing app with color palette, brush sizes, canvas clear, and exit button.

## Hardware Pinout (ESP32-S3-DevKitC-1 N16R8)

### ILI9341 (16-bit i8080 Parallel Bus)

| LCD Pin | ESP32-S3 GPIO | Description |
| :--- | :--- | :--- |
| **DB0 – DB7** | `GPIO 4, 5, 6, 7, 15, 16, 17, 18` | Data bus low byte (also used for scanline readback) |
| **DB8 – DB15** | `GPIO 8, 9, 10, 11, 12, 13, 14, 21` | Data bus high byte |
| **WR** | `GPIO 38` | Write strobe (16 MHz PCLK) |
| **DC (RS)** | `GPIO 39` | Data / Command select |
| **CS** | `GPIO 40` | Chip Select (active low) |
| **RST** | `GPIO 41` | Hardware Reset |
| **BL** | `GPIO 42` | Backlight control |
| **RD** | `GPIO 3` | Read strobe (used for `0x45` V-Sync scanline polling) |

### XPT2046 Touch Controller (SPI2)

| Touch Pin | ESP32-S3 GPIO | Notes |
| :--- | :--- | :--- |
| **T_IRQ (PEN)** | `GPIO 1` | Touch interrupt (active low, internal pull-up) |
| **T_CLK (SCK)** | `GPIO 2` | SPI Clock (2 MHz) |
| **T_DIN (MOSI)** | `GPIO 45` | Strapping pin (`VDD_SPI`) — do **not** add external pull-up |
| **T_DO (MISO)** | `GPIO 47` | SPI Data Out |
| **T_CS** | `GPIO 48` | Chip Select (10k external pull-up recommended) |

## Build & Flash (ESP-IDF v5.x)

The project uses `sdkconfig.defaults` configured for **ESP32-S3** with **16 MB QIO Flash (80 MHz)**, **8 MB Octal PSRAM (80 MHz)**, and **240 MHz CPU**.

```bash
idf.py build
idf.py -p COMx -b 2000000 flash monitor
```

### Touch Calibration
- On first boot (when NVS is empty), a 3-point crosshair calibration runs automatically and saves the matrix to NVS.
- To **force recalibration** at any time, hold a finger/stylus on the screen while pressing the **RST** button.


---

# ESP32-S3 + ILI9341 (16-bit Intel 8080) ze sprzętowym V-Sync i dotykiem XPT2046

Wysokowydajny silnik graficzny dla układu **ESP32-S3 (N16R8)** obsługujący wyświetlacz **ILI9341 240×320 TFT LCD** po **16-bitowej równoległej magistrali Intel 8080** z wykorzystaniem GDMA, bufora ramki w pamięci Octal PSRAM, sprzętowej synchronizacji V-Sync bez rozrywania obrazu (`Get Scanline 0x45`) oraz skalibrowanego panelu dotykowego (**XPT2046**).

## Główne cechy projektu
- **16-bitowa szyna równoległa i8080 @ 16 MHz (32 MB/s):** Pełna klatka 240×320 RGB565 (153.6 KB) wysyłana przez GDMA w **~4.8 ms**.
- **Sprzętowy V-Sync bez tearingu (62.5 Hz):** Odczyt wewnętrznego licznika linii skanowania ILI9341 (`0x45`) poprzez bezpośrednie przełączanie rejestrów GPIO na liniach `D0..D7` i `RD` w celu synchronizacji wysyłania klatek z wygaszaniem pionowym.
- **Lekki silnik graficzny 2D/3D (`gfx`):** Szybkie linie Bresenhama, okręgi, wypełnione prymitywy, 13 klasycznych dem 2D oraz obracająca się w czasie rzeczywistym kula 3D złożona z 512 punktów wektorowych.
- **Obsługa dotyku XPT2046 + zapis kalibracji w NVS:** Sprzętowy sterownik SPI z filtrowaniem medianowym, 3-punktową kalibracją afiniczną Carlosa Vidalesa (arytmetyka stałoprzecinkowa 64-bit) oraz trwałym zapisem macierzy w pamięci nieulotnej NVS.
- **Wbudowana aplikacja Paint:** Interaktywny program do rysowania z wyborem kolorów, grubości pędzla, czyszczeniem płótna oraz przyciskiem wyjścia.

## Rozpiska połączeń (ESP32-S3-DevKitC-1 N16R8)

### Wyświetlacz ILI9341 (16-bitowa szyna równoległa i8080)

| Pin LCD | Pin ESP32-S3 | Opis |
| :--- | :--- | :--- |
| **DB0 – DB7** | `GPIO 4, 5, 6, 7, 15, 16, 17, 18` | Młodszy bajt danych (używany również do odczytu linii skanowania) |
| **DB8 – DB15** | `GPIO 8, 9, 10, 11, 12, 13, 14, 21` | Starszy bajt danych |
| **WR** | `GPIO 38` | Sygnał zapisu (zegar 16 MHz PCLK) |
| **DC (RS)** | `GPIO 39` | Wybór Dane / Komenda |
| **CS** | `GPIO 40` | Chip Select (aktywny stan niski) |
| **RST** | `GPIO 41` | Sprzętowy reset wyświetlacza |
| **BL** | `GPIO 42` | Sterowanie podświetleniem |
| **RD** | `GPIO 3` | Sygnał odczytu (używany do odpytywania linii skanowania `0x45` dla V-Sync) |

### Kontroler dotyku XPT2046 (SPI2)

| Pin dotyku | Pin ESP32-S3 | Uwagi |
| :--- | :--- | :--- |
| **T_IRQ (PEN)** | `GPIO 1` | Przerwanie dotyku (stan niski = dotyk, wewnętrzny pull-up) |
| **T_CLK (SCK)** | `GPIO 2` | Zegar SPI (2 MHz) |
| **T_DIN (MOSI)** | `GPIO 45` | Pin strappingowy (`VDD_SPI`) — **nie** dodawać zewnętrznego rezystora pull-up |
| **T_DO (MISO)** | `GPIO 47` | Wyjście danych SPI z XPT2046 |
| **T_CS** | `GPIO 48` | Chip Select (zalecany zewnętrzny rezystor pull-up 10k) |

## Kompilacja i wgrywanie (ESP-IDF v5.x)

Projekt korzysta z pliku `sdkconfig.defaults` skonfigurowanego dla układu **ESP32-S3** z pamięcią **16 MB QIO Flash (80 MHz)**, **8 MB Octal PSRAM (80 MHz)** oraz taktowaniem **CPU 240 MHz**.

```bash
idf.py build
idf.py -p COMx -b 2000000 flash monitor
```

### Kalibracja panelu dotykowego
- Przy pierwszym uruchomieniu (gdy pamięć NVS jest pusta) automatycznie uruchamia się 3-punktowa kalibracja z krzyżykami, a wyliczona macierz zapisywana jest w NVS.
- Aby **wymusić ponowną kalibrację** w dowolnym momencie, przytrzymaj palec lub rysik na ekranie podczas wciskania przycisku **RST**.

[YouTube LANDSCAPE](https://www.youtube.com/watch?v=FPjnL6R-PQc)

[YouTube](https://youtube.com/shorts/--dZLGKOjks)


![Screenshot](PICTURES/0.png)
![Screenshot](PICTURES/1.jpg)
![Screenshot](PICTURES/2.jpg)
![Screenshot](PICTURES/3.jpg)
![Screenshot](PICTURES/4.jpg)
![Screenshot](PICTURES/5.jpg)
![Screenshot](PICTURES/6.jpeg)
![Screenshot](PICTURES/7.jpeg)
![Screenshot](PICTURES/8.jpeg)
![Screenshot](PICTURES/9.jpeg)
