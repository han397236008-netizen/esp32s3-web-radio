/*
 * ESP32-S3 网络收音机
 * WiFi + HTTP 音频流 -> I2S(MAX98357A) -> 喇叭
 * OLED 显示电台 / 曲目 / 音量，四键控制
 */
#include <Arduino.h>
#include <WiFi.h>
#include <U8g2lib.h>
#include "Audio.h"
#include "config.h"

Audio audio;
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);

static int  s_station = 0;
static int  s_volume  = BOOT_VOLUME;
static String s_title;
static bool s_dirty = true;
static unsigned long s_lastDraw = 0;
static unsigned long s_wifiTry  = 0;

struct Button {
  uint8_t pin;
  bool stable;
  bool lastRead;
  unsigned long t;
};

static Button bVolUp   = {BTN_VOL_UP,   HIGH, HIGH, 0};
static Button bVolDown = {BTN_VOL_DOWN, HIGH, HIGH, 0};
static Button bPrev    = {BTN_PREV,     HIGH, HIGH, 0};
static Button bNext    = {BTN_NEXT,     HIGH, HIGH, 0};

static void drawUI();

static void buttonsBegin() {
  const uint8_t pins[] = {BTN_VOL_UP, BTN_VOL_DOWN, BTN_PREV, BTN_NEXT};
  for (uint8_t p : pins) pinMode(p, INPUT_PULLUP);
}

/* 低电平有效，带上拉，40ms 消抖；返回 true 表示刚按下 */
static bool pressed(Button &b) {
  bool v = digitalRead(b.pin);
  if (v != b.lastRead) {
    b.lastRead = v;
    b.t = millis();
    return false;
  }
  if (millis() - b.t < DEBOUNCE_MS) return false;
  if (v != b.stable) {
    b.stable = v;
    return v == LOW;
  }
  return false;
}

/* 按屏宽截断，不切断 UTF-8 多字节字符 */
static String fit(const String &s, int maxW) {
  if (oled.getUTF8Width(s.c_str()) <= maxW) return s;
  String out;
  int i = 0;
  int n = s.length();
  while (i < n) {
    uint8_t c = (uint8_t)s[i];
    int step = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
    String t = out + s.substring(i, i + step);
    if (oled.getUTF8Width(t.c_str()) > maxW) break;
    out = t;
    i += step;
  }
  return out;
}

static void drawUI() {
  oled.clearBuffer();

  oled.setFont(u8g2_font_wqy12_t_gb2312b);
  oled.drawUTF8(0, 12, fit(String(STATIONS[s_station].name), 128).c_str());
  oled.drawHLine(0, 16, 128);

  String title = s_title;
  String line1 = fit(title, 128);
  oled.drawUTF8(0, 32, line1.c_str());
  if (line1.length() < title.length()) {
    String line2 = fit(title.substring(line1.length()), 128);
    oled.drawUTF8(0, 46, line2.c_str());
  }

  char info[32];
  snprintf(info, sizeof(info), "Vol %d/%d  %d dBm", s_volume, MAX_VOLUME, WiFi.RSSI());
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 62, info);

  oled.sendBuffer();
  s_dirty = false;
}

static void setVolume(int v) {
  if (v < 0) v = 0;
  if (v > MAX_VOLUME) v = MAX_VOLUME;
  s_volume = v;
  audio.setVolume(s_volume);
  s_dirty = true;
}

static void playStation(int idx) {
  idx = (idx % STATION_COUNT + STATION_COUNT) % STATION_COUNT;
  s_station = idx;
  s_title = String(STATIONS[idx].name);
  audio.stopSong();
  if (!audio.connecttohost(STATIONS[idx].url)) s_title = "连接失败，检查 URL";
  s_dirty = true;
}

void setup() {
  Serial.begin(115200);
  delay(300);

  buttonsBegin();
  oled.begin();
  oled.setFont(u8g2_font_wqy12_t_gb2312b);
  oled.clearBuffer();
  oled.drawUTF8(0, 20, "网络收音机");
  oled.drawUTF8(0, 40, "连接 WiFi...");
  oled.sendBuffer();

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) delay(200);
  Serial.printf("WiFi %s, IP %s\n",
                WiFi.status() == WL_CONNECTED ? "OK" : "FAIL",
                WiFi.localIP().toString().c_str());

  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(s_volume);
  playStation(0);
}

void loop() {
  audio.loop();

  if (pressed(bVolUp))   setVolume(s_volume + VOLUME_STEP);
  if (pressed(bVolDown)) setVolume(s_volume - VOLUME_STEP);
  if (pressed(bPrev))    playStation(s_station - 1);
  if (pressed(bNext))    playStation(s_station + 1);

  if (WiFi.status() != WL_CONNECTED && millis() - s_wifiTry > 10000) {
    s_wifiTry = millis();
    WiFi.reconnect();
  }

  if (s_dirty || millis() - s_lastDraw > 1000) {
    s_lastDraw = millis();
    drawUI();
  }
}

/* ---------- ESP32-audioI2S 回调 ---------- */
void audio_info(const char *info) { Serial.printf("[audio] %s\n", info); }
void audio_showstation(const char *info) { s_title = String(info); s_dirty = true; }
void audio_showstreamtitle(const char *info) { s_title = String(info); s_dirty = true; }
void audio_id3data(const char *) {}
void audio_bitrate(const char *) {}
void audio_icyurl(const char *) {}
void audio_lasthost(const char *) {}
void audio_eof_mp3(const char *) {}
void audio_eof_stream(const char *) {}
void audio_eof_speech(const char *) {}
