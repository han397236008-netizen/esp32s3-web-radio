# ESP32-S3 网络收音机

基于 ESP32-S3 的 WiFi 网络收音机：HTTP 音频流 → I2S 数字功放 → 喇叭，0.96 寸 OLED 显示状态，四颗按键控制音量和换台。

## 功能

- 连接 2.4GHz WiFi，断线每 10 秒自动重连
- 通过 ESP32-audioI2S 播放 HTTP/HTTPS 音频流（MP3 / AAC）
- MAX98357A I2S 数字功放直出，无需 DAC，底噪明显低于模拟输出
- OLED 显示：电台名 / 曲目（ICY 标题）/ 音量 / WiFi 信号强度
- 四键控制：音量加、音量减、上一台、下一台
- 开机音量固定 **5 级**（0 ~ 21 可调）

## 硬件接线

| 模块 | 模块引脚 | ESP32-S3 |
| --- | --- | --- |
| MAX98357A 功放 | VIN | 5V（3.3V 也可，音量偏小） |
| | GND | GND |
| | BCLK | GPIO4 |
| | LRC | GPIO5 |
| | DIN | GPIO6 |
| | + / - | 8Ω 3W 喇叭 |
| SSD1306 OLED | VCC | 3V3 |
| | GND | GND |
| | SDA | GPIO8 |
| | SCL | GPIO9 |
| 按键 ×4 | 一端 | GPIO1 / GPIO2 / GPIO17 / GPIO18 |
| | 另一端 | GND |

引脚全部在 `include/config.h` 里改，改完重新编译即可，不用动主程序。

## 编译与烧录

### 方式一：PlatformIO（推荐）

```bash
pio run                 # 编译
pio run -t upload       # 烧录
pio device monitor      # 看串口日志
```

### 方式二：Arduino IDE

1. 开发板选 **ESP32S3 Dev Module**
2. Flash Size：**16MB**（按板子实际容量选），Partition Scheme：**16M Flash (3MB APP/9.9MB FATFS)**
3. PSRAM：板子是 N16R8 就选 **OPI PSRAM**
4. 库管理器安装 **ESP32-audioI2S**（schreibfaul1）和 **U8g2**（olikraus）
5. 把 `src/main.cpp` 改成 `.ino`，`config.h` 一起放进 sketch 目录

## 使用

1. 改 `include/config.h` 里的 `WIFI_SSID` / `WIFI_PASS`
2. 把 `STATIONS[]` 换成你自己的电台地址
3. 烧录后开机自动连 WiFi 并播放第一个电台

| 按键 | GPIO | 作用 |
| --- | --- | --- |
| 声音加 | 1 | 音量 +1（最大 21） |
| 声音减 | 2 | 音量 -1（最小 0） |
| 上一台 | 17 | 切到上一个电台 |
| 下一台 | 18 | 切到下一个电台 |

## 常见问题

- **没声音**：先确认功放 VIN 供电（3.3V/5V）和喇叭接线；再确认 `I2S_BCLK/LRC/DOUT` 三个引脚和接线一致；SD_MODE 悬空即左右声道混合。
- **一直“连接失败”**：地址必须是音频直链（`.mp3` / icecast 流），`m3u8`（HLS）和网页地址都播不了；国外电台国内可能被墙。
- **播放卡顿**：优先用 2.4GHz 强信号 AP、离路由器近一点；ESP32 只支持 2.4GHz，连不上 5GHz。
- **中文显示成方块**：`u8g2_font_wqy12_t_gb2312b` 只含 GB2312 常用字，曲目里的生僻字/表情会缺字，属正常现象。
- **WiFi 连不上**：SSID 里不要带中文和空格；确认路由器没开 MAC 白名单。

## 目录结构

```
.
├── include/config.h    # WiFi、引脚、音量、电台列表 —— 只改这个文件
├── src/main.cpp        # 主程序：WiFi + 音频流 + I2S + OLED + 按键
├── platformio.ini      # PlatformIO 配置
└── README.md
```

## 许可

MIT
