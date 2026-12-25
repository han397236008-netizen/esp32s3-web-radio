#pragma once

// ============ WiFi（ESP32-S3 只支持 2.4GHz）============
#define WIFI_SSID "你的WiFi名称"
#define WIFI_PASS "你的WiFi密码"

// ============ I2S 数字功放 MAX98357A ============
#define I2S_BCLK 4
#define I2S_LRC  5
#define I2S_DOUT 6

// ============ 0.96 寸 OLED SSD1306（I2C）============
#define OLED_SDA  8
#define OLED_SCL  9
#define OLED_ADDR 0x3C

// ============ 按键（一端接 GPIO，另一端接 GND，内部上拉）============
#define BTN_VOL_UP   1   // 声音加
#define BTN_VOL_DOWN 2   // 声音减
#define BTN_PREV     17  // 上一台
#define BTN_NEXT     18  // 下一台
#define DEBOUNCE_MS  40

// ============ 音量（0 ~ 21）============
#define BOOT_VOLUME  5   // 开机音量 = 5 级
#define VOLUME_STEP  1
#define MAX_VOLUME   21

// ============ 电台列表 ============
// 换成你自己的地址即可，按 A 键/B 键循环切换。
// 必须是直链（icecast/shoutcast 的 mp3、aac 流），m3u8 这类 HLS 地址播放不了。
struct Station {
  const char *name;
  const char *url;
};

static const Station STATIONS[] = {
  {"SomaFM Groove Salad", "https://ice1.somafm.com/groovesalad-128-mp3"},
  {"Classic FM",         "http://vis.media-ice.musicradio.com/ClassicFMMP3"},
  {"Radio Swiss Jazz",   "http://stream.srg-ssr.ch/m/rsj/mp3_128"},
  {"NPO Radio 1",        "http://icecast.omroep.nl/radio1-bb-mp3"},
};

static const int STATION_COUNT = sizeof(STATIONS) / sizeof(STATIONS[0]);
