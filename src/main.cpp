#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <PZEM004Tv30.h>

// forward declarations (funzioni definite in debug_pzem.cpp)
extern void initDebugPZEM();
extern void debugPZEMPoll();

// TFT pin mapping (impostazioni confermate)
#define TFT_CS   5
#define TFT_DC   16
#define TFT_RST  17

// VSPI pins ESP32
#define SPI_SCLK 18
#define SPI_MISO 19
#define SPI_MOSI 23

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

struct MeterReading {
  float V = NAN;
  float A = NAN;
  float W = NAN;
  float Wh = NAN;
  float freq = NAN;
  float pf = NAN;
  bool valid() const { return !isnan(V) || !isnan(A) || !isnan(W); }
};

static MeterReading currentReading;

unsigned long lastUpdate = 0;
const unsigned long updateInterval = 1000; // ms

// helper: stampa float o placeholder
static void printValueOrDash(char *buf, size_t len, float v, const char *fmt) {
  if (isnan(v)) snprintf(buf, len, "--");
  else snprintf(buf, len, fmt, v);
}

void drawLayout() {
  // schermo pulito, nessuna cornice, spazio per 4 righe di valori
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);
  // non stampiamo alcun titolo per massimizzare lo spazio
  // lasciamo solo etichette minime vicino ai valori (disegnate da updateDisplay)
}

void updateDisplay(const MeterReading &m) {
  char buf[40];

  // layout a 4 righe, tutte con la stessa dimensione (intermedia: textSize 2)
  const int rowH = 30;
  const int gap = 4;
  int y0 = 6;

  // pulisco le quattro aree (evita sfarfallii residui)
  for (int i = 0; i < 4; ++i) {
    int y = y0 + i * (rowH + gap);
    tft.fillRect(0, y, tft.width(), rowH, ST77XX_BLACK);
  }

  // Imposto dimensione testo comune
  tft.setTextSize(2);

  // --- Potenza (prima riga)
  int y = y0;
  tft.setTextColor(ST77XX_YELLOW);
  if (isnan(m.W)) snprintf(buf, sizeof(buf), "P: --.- W");
  else snprintf(buf, sizeof(buf), "P: %.1f W", m.W);
  tft.setCursor(8, y + 6);
  tft.print(buf);

  // --- Tensione (seconda riga)
  y += rowH + gap;
  tft.setTextColor(ST77XX_CYAN);
  if (isnan(m.V)) snprintf(buf, sizeof(buf), "V: --.- V");
  else snprintf(buf, sizeof(buf), "V: %.1f V", m.V);
  tft.setCursor(8, y + 6);
  tft.print(buf);

  // --- Corrente (terza riga)
  y += rowH + gap;
  tft.setTextColor(ST77XX_GREEN);
  if (isnan(m.A)) snprintf(buf, sizeof(buf), "A: --.--- A");
  else snprintf(buf, sizeof(buf), "A: %.3f A", m.A);
  tft.setCursor(8, y + 6);
  tft.print(buf);

  // --- Valore aggiuntivo (energia Wh) (quarta riga)
  y += rowH + gap;
  tft.setTextColor(ST77XX_WHITE);
  if (isnan(m.Wh)) snprintf(buf, sizeof(buf), "E: ---- Wh");
  else snprintf(buf, sizeof(buf), "E: %.0f Wh", m.Wh);
  tft.setCursor(8, y + 6);
  tft.print(buf);
}

void setupDisplay() {
  // init SPI and TFT
  SPI.begin(SPI_SCLK, SPI_MISO, SPI_MOSI);
  // hardware reset if available
  if (TFT_RST >= 0) {
    pinMode(TFT_RST, OUTPUT);
    digitalWrite(TFT_RST, LOW);
    delay(50);
    digitalWrite(TFT_RST, HIGH);
    delay(120);
  }
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  drawLayout();
  // iniziale valori placeholder
  updateDisplay(currentReading);
}

// PZEM UART pins (non confliggono con TFT DC/RST)
#define PZEM_RX 4   // ESP RX <- PZEM TX (via level shifter)
#define PZEM_TX 26  // ESP TX -> PZEM RX (via level shifter)  <-- changed from 2 to 26

// HardwareSerial per PZEM (UART2)
HardwareSerial serialPZEM(2);
PZEM004Tv30 pzem(serialPZEM, PZEM_RX, PZEM_TX);

void setupPZEM() {
  // inizializza la UART usata dal PZEM (9600 baud)
  serialPZEM.begin(9600, SERIAL_8N1, PZEM_RX, PZEM_TX);
  delay(50);
  Serial.println("PZEM serial ready");
}

void pollPZEMReading(MeterReading &m) {
  // leggere valori dal modulo PZEM
  m.V = pzem.voltage();
  m.A = pzem.current();
  m.W = pzem.power();
  m.Wh = pzem.energy();

  // alcuni moduli possono fornire freq/pf: se la libreria li espone, potresti usare:
  // m.freq = pzem.frequency();
  // m.pf   = pzem.pf();

  Serial.printf("PZEM: V=%.1f A=%.3f P=%.1f E=%.0f\n",
                isnan(m.V)?0.0f:m.V,
                isnan(m.A)?0.0f:m.A,
                isnan(m.W)?0.0f:m.W,
                isnan(m.Wh)?0.0f:m.Wh);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  setupDisplay();
  setupPZEM();            // esistente: inizializza pzem + serialPZEM
  initDebugPZEM();        // aggiungi questa riga
}

void loop() {
  unsigned long now = millis();
  if (now - lastUpdate >= updateInterval) {
    lastUpdate = now;
    pollPZEMReading(currentReading);
    updateDisplay(currentReading);
  }

  // debug raw UART: commenta se non serve
  // debugPZEMPoll();

  delay(1000); // rallenta il debug per leggibilità
}