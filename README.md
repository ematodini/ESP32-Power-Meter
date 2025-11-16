# ESP32 Power Meter

Progetto per leggere un modulo PZEM-004T v3.0 e visualizzare i valori su display ST7735 con ESP32 (PlatformIO + Arduino).

Caratteristiche
- Letture: tensione (V), corrente (A), potenza (W), energia (Wh) dal modulo PZEM
- Display: ST7735 (Adafruit_ST7735)
- Smoothing/medie non ancora implementati (da aggiungere)
- Configurazione UART per PZEM e debug raw disponibile

Pin principali (configurati nel codice)
- TFT: CS = GPIO5, DC = GPIO16, RST = GPIO17  
- SPI (VSPI): SCLK = GPIO18, MOSI = GPIO23, MISO = GPIO19  
- PZEM UART: RX (ESP riceve) = GPIO4, TX (ESP trasmette) = GPIO26

Cablaggio essenziale
- Display VCC -> 3.3V, GND -> GND, SCL -> GPIO18, SDA -> GPIO23, CS -> GPIO5, DC -> GPIO16, RST -> GPIO17, BLK -> 3.3V (o GPIO con MOSFET)
- PZEM VCC -> alimentazione richiesta dal modulo (verificare 5V/3.3V), PZEM GND -> GND comune
- PZEM TX -> level shifter HV -> LV -> ESP GPIO4 (RX)
- ESP GPIO26 (TX) -> level shifter LV -> HV -> PZEM RX
- Se PZEM è TTL 3.3V è possibile collegare TX/RX direttamente (sempre GND comune)

Build & upload (PlatformIO)
```bash
cd "/Users/emanueletodini/Documents/PlatformIO/Projects/Power Meter ESP32"
~/.platformio/penv/bin/pio run -e esp32dev -t upload
~/.platformio/penv/bin/pio device monitor -p /dev/cu.usbserial-240 -b 115200
```

Note
- Verificare VCC del display = 3.3V.
- Se usi level shifter, assicurati OE/EN abilitato e VCCA=3.3V VCCB=5V.
- Configurazioni e pin già applicati nel file `src/main.cpp`.
