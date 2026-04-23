// Bad Apple!! for TTGO T-Display ESP32
// Screen: ST7789 240x135 TFT Color
// Video data: LittleFS /video.bin (SSD1306 1bpp, 128x64, 1024 bytes/frame)

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <LittleFS.h>

#define SRC_W  128
#define SRC_H  64
#define DST_W  240
#define DST_H  135
#define FPS    10
#define FDELAY (1000 / FPS)
#define FBYTES (SRC_W * SRC_H / 8)

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);
uint8_t buf[FBYTES];

void showError(const char* msg) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(5, 50);
  tft.println(msg);
  while (true) delay(1000);
}

inline bool getPixel(int x, int y) {
  return (buf[(y / 8) * SRC_W + x] >> (y % 8)) & 1;
}

void renderFrame() {
  for (int dy = 0; dy < DST_H; dy++) {
    int sy = dy * SRC_H / DST_H;
    for (int dx = 0; dx < DST_W; dx++) {
      spr.drawPixel(dx, dy, getPixel(dx * SRC_W / DST_W, sy) ? TFT_WHITE : TFT_BLACK);
    }
  }
  spr.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(30, 55);
  tft.print("Bad Apple!!");
  spr.createSprite(DST_W, DST_H);
  spr.setColorDepth(16);
  if (!LittleFS.begin(true)) showError("LittleFS fail!");
  if (!LittleFS.exists("/video.bin")) showError("video.bin missing");
  File f = LittleFS.open("/video.bin", "r");
  Serial.printf("Frames: %d at %d fps\n", (int)(f.size()/FBYTES), FPS);
  f.close();
  tft.fillScreen(TFT_BLACK);
}

void loop() {
  File f = LittleFS.open("/video.bin", "r");
  if (!f) { delay(2000); return; }
  uint32_t n=0, t0=millis();
  while (f.available() >= FBYTES) {
    uint32_t ft = millis();
    f.read(buf, FBYTES);
    renderFrame();
    n++;
    uint32_t el = millis() - ft;
    if (el < FDELAY) delay(FDELAY - el);
  }
  f.close();
  Serial.printf("Done: %u frames, %.1f fps\n", n, n*1000.0f/(millis()-t0));
  delay(500);
}
