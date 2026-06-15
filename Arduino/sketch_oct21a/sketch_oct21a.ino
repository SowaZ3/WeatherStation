#define USE_SPECIAL
#include "user_special.h"        /
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <MCUFRIEND_kbv.h>

#define BTN_NEXT 5  

#define COL_BLACK   0x0000
#define COL_WHITE   0xFFFF
#define COL_RED     0xF800
#define COL_GREEN   0x07E0
#define COL_BLUE    0x001F
#define COL_YELLOW  0xFFE0
#define COL_CYAN    0x07FF
#define COL_ORANGE  0xFD20
#define COL_GREY    0xC618
#define COL_DGREY   0x7BEF
#define COL_SKY     0x5D1B

MCUFRIEND_kbv tft;

struct City { const char* name; const char* lat; const char* lon; };
City cities[] = {
  {"Mexico City", "19.4326",  "-99.1332"},
  {"Miami",       "25.7617",  "-80.1918"},
  {"Warszawa",    "52.2297",  "21.0122"},
  {"Lublin",      "51.2465",  "22.5684"},
  {"Tokyo",       "35.6762",  "139.6503"}
};
int cityIndex = DEFAULT_CITY_INDEX;

struct CurrentWeather {
  float temperatureC = NAN;
  float windKmh      = NAN;
  int   weatherCode  = -1;
  String timeISO; // "YYYY-MM-DDTHH:MM"
  bool valid() const { return !isnan(temperatureC) && !isnan(windKmh) && weatherCode >= 0; }
};

// --- Utils ---
String buildWeatherUrl() {
  String url = "https://api.open-meteo.com/v1/forecast?";
  url += "latitude=";  url += cities[cityIndex].lat;
  url += "&longitude="; url += cities[cityIndex].lon;
  url += "&current=temperature_2m,weather_code,wind_speed_10m";
  url += "&wind_speed_unit=kmh&timezone=auto";
  return url;
}
const char* codeToText(int code) {
  if (code == 0) return "Bezchmurnie";
  if (code == 1 || code == 2) return "Czesciowe chmury";
  if (code == 3) return "Pochmurno";
  if (code == 45 || code == 48) return "Mgla";
  if (code == 51 || code == 53 || code == 55) return "Mzawka";
  if (code == 61 || code == 63 || code == 65) return "Deszcz";
  if (code == 66 || code == 67) return "Marznacy deszcz";
  if (code == 71 || code == 73 || code == 75) return "Snieg";
  if (code == 77) return "Ziarnisty snieg";
  if (code == 80 || code == 81 || code == 82) return "Przelotny deszcz";
  if (code == 85 || code == 86) return "Przelotny snieg";
  if (code == 95) return "Burza";
  if (code == 96 || code == 99) return "Burza z gradem";
  return "Nieznany";
}
uint16_t colorForConditions(int code) {
  if (code == 0) return COL_GREEN;                      // bezchmurnie
  if (code == 3) return COL_GREY;                       // pochmurno
  if (code == 45 || code == 48) return COL_DGREY;       // mgła
  if (code == 61 || code == 63 || code == 65 || code == 80 || code == 81 || code == 82) return COL_CYAN;   // deszcz
  if (code == 71 || code == 73 || code == 75 || code == 77 || code == 85 || code == 86) return COL_WHITE;  // snieg
  if (code == 95 || code == 96 || code == 99) return COL_YELLOW; // burza
  return COL_GREEN;
}
String formatDateTime(const String& iso) {  // "YYYY-MM-DDTHH:MM" -> "DD.MM.YYYY HH:MM"
  if (iso.length() < 16) return iso;
  String yyyy = iso.substring(0,4);
  String mm   = iso.substring(5,7);
  String dd   = iso.substring(8,10);
  String hm   = iso.substring(11,16);
  return dd + "." + mm + "." + yyyy + " " + hm;
}

// --- HTTP + JSON ---
bool fetchCurrent(CurrentWeather& out, String& err) {
  WiFiClientSecure client; client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, buildWeatherUrl())) { err = "begin()"; return false; }
  http.setUserAgent("ESP32/WeatherUI");
  http.setTimeout(10000);
  int code = http.GET();
  if (code != 200) { err = "HTTP " + String(code); http.end(); return false; }
  String body = http.getString();
  http.end();
  if (body.isEmpty()) { err = "empty"; return false; }
  DynamicJsonDocument doc(6144);
  auto e = deserializeJson(doc, body);
  if (e) { err = e.c_str(); return false; }
  JsonObject cur = doc["current"];
  if (cur.isNull()) { err = "no 'current'"; return false; }
  out.temperatureC = cur["temperature_2m"] | NAN;
  out.windKmh      = cur["wind_speed_10m"] | NAN;
  out.weatherCode  = cur["weather_code"]   | -1;
  out.timeISO      = String((const char*)cur["time"]);
  if (!out.valid()) { err = "incomplete"; return false; }
  return true;
}

// --- Icons ---
void iconSun(int x,int y,int s,uint16_t col=COL_YELLOW){
  tft.fillCircle(x,y,s,col);
  for(int i=0;i<8;++i){ float a=i*3.14159f/4; int x1=x+s*1.6*cos(a),y1=y+s*1.6*sin(a); int x2=x+s*2.2*cos(a),y2=y+s*2.2*sin(a); tft.drawLine(x1,y1,x2,y2,col); }
}
void iconCloud(int x,int y,int s,uint16_t fill=COL_SKY,uint16_t edge=COL_WHITE){
  tft.fillCircle(x-s,y,s,fill);
  tft.fillCircle(x+s,y,s+2,fill);
  tft.fillCircle(x,y-s/2,s+3,fill);
  tft.drawCircle(x-s,y,s,edge);
  tft.drawCircle(x+s,y,s+2,edge);
  tft.drawCircle(x,y-s/2,s+3,edge);
}
void iconRain(int x,int y,int s){ iconCloud(x,y,s); for(int i=-2;i<=2;++i){ int dx=i*(s/1); tft.drawLine(x+dx-2,y+s+6,x+dx,y+s+16,COL_CYAN);} }
void iconSnow(int x,int y,int s){ iconCloud(x,y,s); for(int i=-2;i<=2;++i){ int cx=x+i*(s/1),cy=y+s+10; tft.drawLine(cx-3,cy-3,cx+3,cy+3,COL_WHITE); tft.drawLine(cx-3,cy+3,cx+3,cy-3,COL_WHITE);} }
void iconFog(int x,int y,int s){ iconCloud(x,y,s,COL_DGREY,COL_WHITE); for(int k=0;k<3;++k) tft.drawFastHLine(x-2*s,y+s+6+8*k,4*s,COL_DGREY); }
void iconThunder(int x,int y,int s){ iconCloud(x,y,s); int x0=x,y0=y+s+2; tft.fillTriangle(x0-4,y0,x0+6,y0,x0,y0+14,COL_YELLOW); tft.fillTriangle(x0,y0+10,x0+10,y0+10,x0+4,y0+24,COL_YELLOW); }
void drawIconByCode(int code, int x, int y, int s) {
  if (code == 0) { iconSun(x,y,s); return; }
  if (code == 1 || code == 2) { iconSun(x - s, y - s, s-2); iconCloud(x + s/2, y, s); return; }
  if (code == 3) { iconCloud(x,y,s, COL_DGREY, COL_WHITE); return; }
  if (code == 45 || code == 48) { iconFog(x,y,s); return; }
  if (code==51||code==53||code==55||code==61||code==63||code==65||code==66||code==67||code==80||code==81||code==82) { iconRain(x,y,s); return; }
  if (code==71||code==73||code==75||code==77||code==85||code==86) { iconSnow(x,y,s); return; }
  if (code==95||code==96||code==99) { iconThunder(x,y,s); return; }
  iconCloud(x,y,s);
}

// --- City bar ---
void drawCityBar() {
  const int y = 239 - 18;
  tft.drawFastHLine(0, y-2, 320, COL_DGREY);
  int w = 320/5;
  for (int i=0;i<5;++i) {
    int x = i*w;
    tft.drawRect(x, y, w-1, 18, COL_DGREY);
    tft.setTextSize(1);
    tft.setTextColor(i==cityIndex ? COL_YELLOW : COL_WHITE, COL_BLACK);
    tft.setCursor(x+4, y+4);
    tft.print(cities[i].name);
  }
}

// --- Draw full card ---
void drawFullCard(const CurrentWeather& w) {
  tft.fillScreen(COL_BLACK);
  tft.setTextColor(COL_WHITE, COL_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);  tft.print("Pogoda (Open-Meteo)");
  tft.drawFastHLine(10, 34, 300, COL_DGREY);
  tft.setTextColor(COL_ORANGE, COL_BLACK);
  tft.setCursor(10, 40);  tft.print(cities[cityIndex].name);

  // icon placing
  drawIconByCode(w.weatherCode, 70, 120, 20);

  // data column
  const int xCol = 140;
  int y = 74;

  //temp
  tft.setTextWrap(false); 
  tft.setTextSize(3);
  tft.setTextColor(COL_CYAN, COL_BLACK);
  tft.setCursor(xCol, y);
  char line[64];
  snprintf(line, sizeof(line), "T: %.1f C", w.temperatureC);
  tft.print(line);
  y += 36;

  //wind
  tft.setTextSize(2);
  tft.setTextColor(COL_YELLOW, COL_BLACK);
  tft.setCursor(xCol, y);
  snprintf(line, sizeof(line), "Wiatr: %.0f km/h", w.windKmh);
  tft.print(line);
  y += 26;

  //weather code
  tft.setTextColor(colorForConditions(w.weatherCode), COL_BLACK);
  tft.setCursor(xCol, y);
  tft.print(codeToText(w.weatherCode));

  // update
  tft.setTextColor(COL_GREY, COL_BLACK);
  tft.setCursor(xCol, 165);
  tft.print("Akt: "); tft.print(formatDateTime(w.timeISO));

  drawCityBar();
}

void drawError(const String& msg) {
  tft.fillScreen(COL_BLACK);
  tft.setTextColor(COL_WHITE, COL_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 10);  tft.print("Pogoda (Open-Meteo)");
  tft.drawFastHLine(10, 34, 300, COL_DGREY);
  tft.setTextColor(COL_RED, COL_BLACK);
  tft.setCursor(10, 70); tft.print("Blad: "); tft.print(msg);
  drawCityBar();
}

// --- Debounce sw ---
bool lastLowNext = false;
bool nextPressed() {
  bool low = (digitalRead(BTN_NEXT) == LOW);
  if (low && !lastLowNext) { lastLowNext = true; return true; }
  if (!low) lastLowNext = false;
  return false;
}

// --- SETUP / LOOP ---
void setup() {
  pinMode(2, OUTPUT); digitalWrite(2, HIGH);          // RD HIGH
  uint16_t id = tft.readID(); if (id == 0xD3D3) id = 0x9341;
  tft.reset(); tft.begin(id); tft.setRotation(1);
  tft.setTextWrap(false);

  pinMode(BTN_NEXT, INPUT_PULLUP);

  // jeden komunikat łączenia (bez nagłówków/migotania)
  tft.fillScreen(COL_BLACK);
  tft.setTextColor(COL_ORANGE, COL_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 60); tft.print("Laczenie z Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);

  CurrentWeather cw; String err;
  if (WiFi.status() == WL_CONNECTED && fetchCurrent(cw, err)) {
    drawFullCard(cw);  // od razu pełny ekran
  } else {
    drawError(WiFi.status() == WL_CONNECTED ? err : "Wi-Fi: blad");
  }
}

void loop() {
  static uint32_t last = 0;

  if (nextPressed()) {
    cityIndex = (cityIndex + 1) % 5;
    CurrentWeather cw; String err;
    if (fetchCurrent(cw, err)) drawFullCard(cw);
    else drawError(err);
    delay(150);
  }

  if (millis() - last > 600000UL) {
    last = millis();
    CurrentWeather cw; String err;
    if (fetchCurrent(cw, err)) drawFullCard(cw);
    else drawError(err);
  }
  delay(50);
}
