#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
WiFiMulti wifiMulti;

// --- DÁTA ---
float temperature   = 0;
float windspeed     = 0;
float winddirection = 270;
int   weathercode   = 0;
float forecastTemp[3]    = {0, 0, 0};
int   forecastCode[3]    = {0, 0, 0};
float forecastWind[3]    = {0, 0, 0};
float forecastWindDir[3] = {270, 270, 270};
unsigned long lastWeather = 0;

// =============================================================
// LGFX - test
// =============================================================
class LGFX : public lgfx::LGFX_Device {
lgfx::Panel_ST7789 _panel;
lgfx::Bus_SPI      _bus;
lgfx::Light_PWM    _light;
public:
LGFX() {
    {
auto cfg      = _bus.config();
cfg.spi_host  = SPI3_HOST;
cfg.freq_write = 40000000;
cfg.pin_sclk  = 40;
cfg.pin_mosi  = 45;
cfg.pin_dc    = 41;
_bus.config(cfg);
_panel.setBus(&_bus);
    }
    {
auto cfg          = _panel.config();
cfg.pin_cs        = 42;
cfg.pin_rst       = 39;
cfg.memory_width  = 172;
cfg.memory_height = 320;
cfg.panel_width   = 172;
cfg.panel_height  = 320;
cfg.offset_x      = 34;
cfg.offset_y      = 0;
_panel.config(cfg);
    }
    {
auto cfg  = _light.config();
cfg.pin_bl = 48;
_light.config(cfg);
_panel.setLight(&_light);
    }
setPanel(&_panel);
  }
};
LGFX lcd;
LGFX_Sprite spr(&lcd);

// =============================================================
// FARBY
// =============================================================
#define C_SUN     spr.color565(0xFF, 0xE0, 0x30)
#define C_SUNRIM  spr.color565(0xFF, 0xA0, 0x00)
#define C_GLOW    spr.color565(0xFF, 0xF0, 0x90)
#define C_CLD     spr.color565(0xFF, 0xFF, 0xFF)
#define C_CLDS    spr.color565(0xBB, 0xCC, 0xDD)
#define C_DIV     spr.color565(0x3A, 0x72, 0xB0)
#define C_WHITE   spr.color565(0xFF, 0xFF, 0xFF)
#define C_LBLUE   spr.color565(0xAA, 0xDD, 0xFF)
#define C_GOLD    spr.color565(0xFF, 0xD7, 0x00)
#define C_SHADE   spr.color565(0x08, 0x1C, 0x38)
#define C_YELLOW2 spr.color565(0xFF, 0xEE, 0x33)
#define C_CYAN    spr.color565(0x88, 0xFF, 0xFF)
#define C_BLACK   spr.color565(0x00, 0x00, 0x00)
#define C_GREY    spr.color565(0x80, 0x80, 0x80)
#define C_LGREY   spr.color565(0xD1, 0xD1, 0xD1)
#define C_RED     spr.color565(0xFF, 0x00, 0x00)
#define C_DRED    spr.color565(0x8B, 0x00, 0x00)
#define C_GREEN   spr.color565(0x00, 0xFF, 0x00)
#define C_DGREEN  spr.color565(0x00, 0x64, 0x00)
#define C_BLUE    spr.color565(0x00, 0x00, 0xFF)
#define C_DBLUE   spr.color565(0x00, 0x00, 0x8B)
#define C_MAGENTA spr.color565(0xFF, 0x00, 0xFF)
#define C_ORANGE  spr.color565(0xFF, 0xA5, 0x00)
#define C_PURPLE  spr.color565(0x80, 0x00, 0x80)
#define C_SKY     spr.color565(0x87, 0xCE, 0xEB)
#define C_MINT    spr.color565(0x98, 0xFF, 0x98)
#define C_CRIMSON spr.color565(0xDC, 0x14, 0x3C)

// =============================================================
// GRADIENT NEBA
// =============================================================
void drawSky() {
for (int y = 0; y < 172; y++) {
float   t = (float)y / 171.0f;
uint8_t r = (uint8_t)(0x29 + t * (0x72 - 0x29));
uint8_t g = (uint8_t)(0x7F + t * (0xC8 - 0x7F));
uint8_t b = (uint8_t)(0xE8 + t * (0xFF - 0xE8));
spr.drawFastHLine(0, y, 320, spr.color565(r, g, b));
  }
}

// =============================================================
// SLNKO
// =============================================================
void drawSun(int cx, int cy, int r) {
for (int dr = r + 18; dr >= r + 8; dr--) {
uint8_t alpha = (uint8_t)(30 + (r + 18 - dr) * 14);
spr.fillCircle(cx, cy, dr, spr.color565(0xFF, 0xF0, alpha > 0xFF ? 0xFF : alpha));
  }
for (int i = 0; i < 16; i++) {
float angle = i * 3.14159f / 8.0f;
float s = sinf(angle), c = cosf(angle);
int len = (i % 2 == 0) ? 18 : 11;
int x1 = cx + (int)((r + 3) * s);
int y1 = cy + (int)((r + 3) * c);
int x2 = cx + (int)((r + 3 + len) * s);
int y2 = cy + (int)((r + 3 + len) * c);
uint16_t lc = (i % 2 == 0) ? C_SUN : C_SUNRIM;
spr.drawLine(x1, y1, x2, y2, lc);
spr.drawLine(x1+1, y1, x2+1, y2, lc);
  }
spr.fillCircle(cx, cy, r,     C_SUN);
spr.drawCircle(cx, cy, r,     C_SUNRIM);
spr.drawCircle(cx, cy, r - 1, C_SUNRIM);
spr.fillCircle(cx - r/3, cy - r/3, r/4, C_GLOW);
}

// =============================================================
// OBLAK
// =============================================================
void drawCloud(int cx, int cy, int s) {
spr.fillCircle(cx + 2,          cy + s*3 + 3, s*5, C_CLDS);
spr.fillCircle(cx + s*8  + 2,   cy      + 3,  s*7, C_CLDS);
spr.fillCircle(cx + s*16 + 2,   cy + s*3 + 3, s*5, C_CLDS);
spr.fillRoundRect(cx - s*5 + 2, cy + s*2 + 3, s*26, s*8, s*3, C_CLDS);
spr.fillCircle(cx,              cy + s*3,     s*5, C_CLD);
spr.fillCircle(cx + s*8,        cy,           s*7, C_CLD);
spr.fillCircle(cx + s*16,       cy + s*3,     s*5, C_CLD);
spr.fillRoundRect(cx - s*5,     cy + s*2,     s*26, s*8, s*3, C_CLD);
}

// =============================================================
// IKONA POČASIA
// =============================================================
void drawWeatherIcon(int code, int cx, int cy, int sz) {
if (code == 0) {
int r = 5 * sz;
for (int i = 0; i < 8; i++) {
float a = i * 3.14159f / 4.0f;
spr.drawLine(cx + (int)((r+2)*sinf(a)), cy + (int)((r+2)*cosf(a)),
cx + (int)((r+6)*sinf(a)), cy + (int)((r+6)*cosf(a)), C_SUN);
    }
spr.fillCircle(cx, cy, r, C_SUN);
spr.drawCircle(cx, cy, r, C_SUNRIM);
  } else if (code <= 3) {
int r = 4 * sz;
spr.fillCircle(cx - r, cy - r, r, C_SUN);
spr.fillCircle(cx,          cy + sz,   3*sz, C_CLD);
spr.fillCircle(cx + 4*sz,   cy - sz,   4*sz, C_CLD);
spr.fillCircle(cx + 8*sz,   cy + sz,   3*sz, C_CLD);
spr.fillRoundRect(cx - 3*sz, cy, 13*sz, 5*sz, 2*sz, C_CLD);
  } else if (code <= 48) {
uint16_t gc = spr.color565(0xAA, 0xAA, 0xBB);
spr.fillCircle(cx,        cy + sz,    3*sz, gc);
spr.fillCircle(cx + 4*sz, cy - sz,    4*sz, gc);
spr.fillCircle(cx + 8*sz, cy + sz,    3*sz, gc);
spr.fillRoundRect(cx - 3*sz, cy, 13*sz, 5*sz, 2*sz, gc);
  } else if (code <= 67) {
uint16_t rc = spr.color565(0x66, 0x88, 0xCC);
spr.fillCircle(cx,        cy,         3*sz, rc);
spr.fillCircle(cx + 4*sz, cy - 2*sz,  4*sz, rc);
spr.fillCircle(cx + 8*sz, cy,         3*sz, rc);
spr.fillRoundRect(cx - 3*sz, cy - sz, 13*sz, 5*sz, 2*sz, rc);
uint16_t dc = spr.color565(0x55, 0xBB, 0xFF);
for (int i = 0; i < 3; i++) spr.fillCircle(cx + i*4*sz, cy + 6*sz, sz, dc);
  } else if (code <= 77) {
uint16_t sc = spr.color565(0xBB, 0xBB, 0xCC);
spr.fillCircle(cx,        cy,         3*sz, sc);
spr.fillCircle(cx + 4*sz, cy - 2*sz,  4*sz, sc);
spr.fillCircle(cx + 8*sz, cy,         3*sz, sc);
spr.fillRoundRect(cx - 3*sz, cy - sz, 13*sz, 5*sz, 2*sz, sc);
for (int i = 0; i < 3; i++) spr.fillCircle(cx + i*4*sz, cy + 6*sz, sz+1, C_CLD);
  } else {
uint16_t bc = spr.color565(0x44, 0x44, 0x66);
spr.fillCircle(cx,        cy,         3*sz, bc);
spr.fillCircle(cx + 4*sz, cy - 2*sz,  4*sz, bc);
spr.fillCircle(cx + 8*sz, cy,         3*sz, bc);
spr.fillRoundRect(cx - 3*sz, cy - sz, 13*sz, 5*sz, 2*sz, bc);
spr.drawLine(cx + 4*sz, cy + 5*sz, cx + 2*sz, cy + 9*sz,  C_SUN);
spr.drawLine(cx + 2*sz, cy + 9*sz, cx + 5*sz, cy + 9*sz,  C_SUN);
spr.drawLine(cx + 5*sz, cy + 9*sz, cx + 3*sz, cy + 13*sz, C_SUN);
  }
}

// =============================================================
// ŠÍPKA SMERU VETRA
// =============================================================
void drawWindArrow(int cx, int cy, float metDeg, int len, uint16_t col) {
float kamDeg  = metDeg + 180.0f;
float dispRad = (0.0f - kamDeg) * 3.14159f / 180.0f;
float dx = cosf(dispRad);
float dy = -sinf(dispRad);
int tx = cx + (int)(dx * len),  ty = cy + (int)(dy * len);
int bx = cx - (int)(dx * len),  by = cy - (int)(dy * len);
spr.drawLine(bx,   by, tx,   ty, col);
spr.drawLine(bx+1, by, tx+1, ty, col);
float headLen = len * 0.5f;
float a1 = dispRad + 2.5f, a2 = dispRad - 2.5f;
spr.drawLine(tx,   ty, tx + (int)(cosf(a1)*headLen),   ty - (int)(sinf(a1)*headLen), col);
spr.drawLine(tx,   ty, tx + (int)(cosf(a2)*headLen),   ty - (int)(sinf(a2)*headLen), col);
spr.drawLine(tx+1, ty, tx + (int)(cosf(a1)*headLen)+1, ty - (int)(sinf(a1)*headLen), col);
spr.drawLine(tx+1, ty, tx + (int)(cosf(a2)*headLen)+1, ty - (int)(sinf(a2)*headLen), col);
}

// =============================================================
// TEXT S TIEŇOM
// =============================================================
void shadText(const char* t, int x, int y, uint16_t col, bool center = false) {
spr.setTextColor(C_SHADE);
center ? spr.drawCenterString(t, x+1, y+1) : spr.drawString(t, x+1, y+1);
spr.setTextColor(col);
center ? spr.drawCenterString(t, x, y) : spr.drawString(t, x, y);
}

// =============================================================
// POPIS POČASIA
// =============================================================
const char* weatherDesc(int code) {
if (code == 0)   return "JASNO";
if (code <= 1)   return "PREVAZ. JASNO";
if (code <= 2)   return "POLOJASNO";
if (code <= 3)   return "OBLACNO";
if (code <= 9)   return "HMLA";
if (code <= 19)  return "HMLA";
if (code <= 29)  return "PREHANKA";
if (code <= 39)  return "HMLA";
if (code <= 49)  return "MRHOLENIE";
if (code <= 59)  return "MRHOLENIE";
if (code <= 69)  return "DAZD";
if (code <= 79)  return "SNEZENIE";
if (code <= 82)  return "LEJAK";
if (code <= 84)  return "SNEH+DAZD";
if (code <= 94)  return "BURKA";
return "BURKA+KRUPY";
}

// =============================================================
// VIETOR V PANELI
// =============================================================
void drawWindPanel(int px, float spd, float dir) {
drawWindArrow(px - 40, 155, dir, 10, C_CYAN);
char wStr[10];
snprintf(wStr, sizeof(wStr), "%.0f km/h", spd);
spr.setFont(&lgfx::v1::fonts::Font2);
shadText(wStr, px + 2, 148, C_LBLUE, true);
}

// =============================================================
// HLAVNÉ KRESLENIE
// =============================================================
void drawDashboard() {
drawSky();
spr.drawFastVLine(106, 0, 172, C_DIV);
spr.drawFastVLine(107, 0, 172, spr.color565(0x1A, 0x45, 0x7A));
spr.drawFastVLine(213, 0, 172, C_DIV);
spr.drawFastVLine(214, 0, 172, spr.color565(0x1A, 0x45, 0x7A));
int aW  = 106;
int aCx = 53;
if (weathercode == 0) {
drawSun(70, 52, 28);
  } else if (weathercode <= 2) {
drawSun(65, 44, 22);
drawCloud(18, 52, 2);
  } else if (weathercode <= 3) {
drawSun(80, 36, 16);
drawCloud(14, 50, 2);
  } else if (weathercode >= 80) {
uint16_t sc = spr.color565(0x44, 0x55, 0x77);
spr.fillCircle(42, 44, 12, sc);
spr.fillCircle(58, 34, 16, sc);
spr.fillCircle(75, 44, 12, sc);
spr.fillRoundRect(30, 36, 48, 16, 6, sc);
spr.drawLine(56, 58, 50, 72, C_SUN);
spr.drawLine(50, 72, 58, 72, C_SUN);
spr.drawLine(58, 72, 52, 86, C_SUN);
  } else {
drawCloud(14, 42, 2);
  }
spr.setFont(&lgfx::v1::fonts::Font0);
shadText(" BANSKA BYSTRICA", 4, 3, C_LBLUE);
char tStr[8];
snprintf(tStr, sizeof(tStr), "%.1f", temperature);
spr.setFont(&lgfx::v1::fonts::Font6);
int tw = spr.textWidth(tStr);
int tx = (aW - tw) / 2 - 14;
if (tx < 1) tx = 1;
int ty = 76;
spr.setTextColor(C_SHADE);
spr.drawString(tStr, tx + 4, ty - 4);
spr.setTextColor(C_WHITE);
spr.drawString(tStr, tx, ty);

int bCx = 108 + 53;
spr.setFont(&lgfx::v1::fonts::Font2);
shadText("ZAJTRA", bCx, 4, C_GOLD, true);
drawWeatherIcon(forecastCode[1], bCx - 14, 42, 3);
spr.setFont(&lgfx::v1::fonts::Font6);
char f1[6]; snprintf(f1, sizeof(f1), "%dC", (int)roundf(forecastTemp[1]));
shadText(f1, bCx, 76, C_WHITE, true);

int cCx = 215 + 52;
spr.setFont(&lgfx::v1::fonts::Font2);
shadText("POZAJTRA", cCx, 4, C_GOLD, true);
drawWeatherIcon(forecastCode[2], cCx - 14, 42, 3);
spr.setFont(&lgfx::v1::fonts::Font6);
char f2[6]; snprintf(f2, sizeof(f2), "%dC", (int)roundf(forecastTemp[2]));
shadText(f2, cCx, 76, C_WHITE, true);

spr.drawFastHLine(0, 122, 320, C_DIV);
spr.drawFastHLine(0, 123, 320, spr.color565(0x1A, 0x45, 0x7A));
for (int y = 124; y < 172; y++) {
float   t  = (float)(y - 124) / 47.0f;
uint8_t r2 = (uint8_t)(0x0D + t * 0x06);
uint8_t g2 = (uint8_t)(0x2B + t * 0x06);
uint8_t b2 = (uint8_t)(0x55 + t * 0x08);
spr.drawFastHLine(0, y, 320, spr.color565(r2, g2, b2));
  }
spr.drawFastVLine(106, 122, 50, C_DIV);
spr.drawFastVLine(213, 122, 50, C_DIV);
spr.setFont(&lgfx::v1::fonts::Font2);
shadText(weatherDesc(weathercode),     aCx, 126, C_LBLUE, true);
shadText(weatherDesc(forecastCode[1]), bCx, 126, C_LBLUE, true);
shadText(weatherDesc(forecastCode[2]), cCx, 126, C_LBLUE, true);
drawWindPanel(aCx, windspeed,        winddirection);
drawWindPanel(bCx, forecastWind[1],  forecastWindDir[1]);
drawWindPanel(cCx, forecastWind[2],  forecastWindDir[2]);
spr.pushSprite(0, 0);
}

// =============================================================
// SPLASH
// =============================================================
void drawSplash(const char* msg) {
for (int y = 0; y < 172; y++) {
float   t = (float)y / 171.0f;
uint8_t r = (uint8_t)(0x29 + t * (0x72 - 0x29));
uint8_t g = (uint8_t)(0x7F + t * (0xC8 - 0x7F));
uint8_t b = (uint8_t)(0xE8 + t * (0xFF - 0xE8));
spr.drawFastHLine(0, y, 320, spr.color565(r, g, b));
  }
drawSun(260, 44, 28);
drawCloud(140, 68, 2);
spr.setFont(&lgfx::v1::fonts::Font2);
shadText(msg, 160, 90, C_WHITE, true);
spr.pushSprite(0, 0);
}

// =============================================================
// HTTP GET
// =============================================================
String getWeather() {
if (wifiMulti.run() != WL_CONNECTED) return "";
HTTPClient http;
http.begin(
"https://api.open-meteo.com/v1/forecast"
"?latitude=48.6967&longitude=19.1276"
"&current_weather=true"
"&daily=temperature_2m_max,weathercode"
",windspeed_10m_max,winddirection_10m_dominant"
"&timezone=auto"
"&forecast_days=3"
  );
int code = http.GET();
Serial.printf("HTTP: %d\n", code);
if (code == 200) {
String payload = http.getString();
http.end();
Serial.printf("Payload: %d B\n", payload.length());
return payload;
  }
http.end();
return "";
}

// =============================================================
// PARSE
// =============================================================
void parseWeather(const String& json) {
DynamicJsonDocument doc(6144);
DeserializationError err = deserializeJson(doc, json);
if (err) {
Serial.printf("JSON err: %s\n", err.c_str());
return;
  }
temperature   = doc["current_weather"]["temperature"]   | 0.0f;
windspeed     = doc["current_weather"]["windspeed"]     | 0.0f;
winddirection = doc["current_weather"]["winddirection"] | 270.0f;
weathercode   = doc["current_weather"]["weathercode"]   | 0;
for (int i = 0; i < 3; i++) {
forecastTemp[i]    = doc["daily"]["temperature_2m_max"][i]         | 0.0f;
forecastCode[i]    = doc["daily"]["weathercode"][i]                | 0;
forecastWind[i]    = doc["daily"]["windspeed_10m_max"][i]          | 0.0f;
forecastWindDir[i] = doc["daily"]["winddirection_10m_dominant"][i] | 270.0f;
  }
Serial.printf("OK: %.1fC wc=%d wind=%.0f dir=%.0f\n",
temperature, weathercode, windspeed, winddirection);
}

// =============================================================
// SETUP
// =============================================================
void setup() {
Serial.begin(115200);
delay(500);
lcd.init();
lcd.setRotation(3);
lcd.invertDisplay(true);
lcd.setBrightness(220);
spr.createSprite(320, 172);

drawSplash("Pripajam WiFi...");

wifiMulti.addAP("Virus infected",       "tazazatazaza");
wifiMulti.addAP("motorola edge 50 fusion", "heslodosiete");

int retry = 0;
while (wifiMulti.run() != WL_CONNECTED && retry < 30) {
delay(500);
Serial.print(".");
retry++;
  }
Serial.println();

if (wifiMulti.run() != WL_CONNECTED) {
Serial.println("WiFi FAIL – restartujem");
drawSplash("WiFi chyba! Restart...");
delay(3000);
ESP.restart();
  }
Serial.println("WiFi OK: " + WiFi.localIP().toString());

drawSplash("Stahujem pocasie...");
String json = getWeather();
if (json.length() < 50) {
Serial.println("Data FAIL – restartujem");
drawSplash("Chyba dat! Restart...");
delay(3000);
ESP.restart();
  }
parseWeather(json);
drawDashboard();
lastWeather = millis();
}

// =============================================================
// LOOP
// =============================================================
void loop() {
if (millis() - lastWeather > 300000UL) {
if (wifiMulti.run() != WL_CONNECTED) {
Serial.println("WiFi stratene – restartujem");
drawSplash("WiFi stratene...");
delay(2000);
ESP.restart();
    }
String json = getWeather();
if (json.length() < 50) {
Serial.println("Chyba dat! Restartujem...");
drawSplash("Chyba dat! Restart...");
delay(2000);
ESP.restart();
    }
parseWeather(json);
drawDashboard();
lastWeather = millis();
  }
delay(5000);
}