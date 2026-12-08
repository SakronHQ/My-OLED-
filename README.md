# My OLED Display

ESP32-S3 ভিত্তিক 128×64 OLED ডেস্ক ডিসপ্লে। এতে animated robot eyes, clock, stopwatch, countdown/timer, pet, games, media ও বিভিন্ন display scene আছে। ESP32-এর Wi-Fi access point-এ ফোন বা কম্পিউটার যুক্ত করে browser থেকে display নিয়ন্ত্রণ করা যায়।

## প্রয়োজনীয় জিনিস

- ESP32-S3 DevKitC-1
- 128×64 I²C OLED module (বর্তমান firmware **SH1106** driver ব্যবহার করে)
- ৪টি jumper wire
- USB data cable
- 2.4 GHz Wi-Fi network, SSID ও password

## OLED wiring

Firmware-এ `Wire.begin(8, 9)` সেট করা আছে, তাই SDA = GPIO 8 এবং SCL = GPIO 9।

```text
ESP32-S3 DevKitC-1          I²C OLED (SH1106, 128×64)
┌──────────────────┐        ┌───────────────────────┐
│ 3V3              ├────────┤ VCC                   │
│ GND              ├────────┤ GND                   │
│ GPIO 8 (SDA)     ├────────┤ SDA                   │
│ GPIO 9 (SCL)     ├────────┤ SCL                   │
└──────────────────┘        └───────────────────────┘
```

```mermaid
graph LR
  ESP[ESP32-S3 DevKitC-1] -->|3V3| VCC[OLED VCC]
  ESP -->|GND| GND[OLED GND]
  ESP -->|GPIO 8 / SDA| SDA[OLED SDA]
  ESP -->|GPIO 9 / SCL| SCL[OLED SCL]
```

OLED-এর pin label দেখে সংযোগ দিন; VCC-তে 3.3V ব্যবহার করুন। OLED-এর controller যদি SSD1306 হয়, `src/main.cpp`-এ U8g2 display constructor-টি SSD1306 model-এর সঙ্গে বদলাতে হবে।

## Build ও ESP32-তে upload

প্রথমে [VS Code](https://code.visualstudio.com/) এবং PlatformIO IDE extension install করুন। তারপর project folder খুলে PlatformIO terminal-এ চালান:

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

`pio run` firmware compile করে। `pio run -t upload` USB দিয়ে connected ESP32-S3-তে firmware upload করে। `pio device monitor` serial output দেখায়; monitor বন্ধ করতে `Ctrl+C` চাপুন। Upload ব্যর্থ হলে USB data cable, সঠিক board/port এবং দরকার হলে ESP32-এর BOOT button পরীক্ষা করুন।

## Wi-Fi সেটআপ

নিজের Wi-Fi নাম ও password দিয়ে local config তৈরি করুন:

```sh
cp src/wifi_local.example.h src/wifi_local.h
```

Windows PowerShell-এ:

```powershell
Copy-Item src/wifi_local.example.h src/wifi_local.h
```

এরপর `src/wifi_local.h`-এ `OLED_WIFI_SSID` ও `OLED_WIFI_PASSWORD`-এর value বদলে আবার upload করুন। `wifi_local.h` local config file—এতে password থাকে।

## GitHub-এ code push

Project folder-এ terminal খুলে:

```sh
git add .
git commit -m "Describe your change"
git push
```

- `git add .` বর্তমান folder-এর tracked পরিবর্তন ও নতুন, ignore না করা file পরের commit-এর জন্য stage করে।
- `git commit -m "..."` staged পরিবর্তনগুলো local Git history-তে সংরক্ষণ করে। Message-এ কী বদলেছেন তা লিখুন।
- `git push` commit-গুলো configured GitHub remote ও বর্তমান branch-এ পাঠায়। প্রথম push-এ upstream সেট না থাকলে `git push -u origin main` চালান; পরের push-এ `git push` যথেষ্ট।

Remote ও branch দেখতে:

```sh
git remote -v
git branch --show-current
```

## বর্তমান ফিচার

- Animated robotic eyes ও mood/scene animation
- Clock, flip clock, analog clock, stopwatch, countdown/timer
- Dog, cat, rabbit-সহ virtual pet এবং dinosaur animation
- Snake, Pong, lunar lander-সহ ছোট game
- Weather, system/HUD, media/equalizer ও crypto display scene
- Browser-based control panel; image/GIF এবং text display options

## Project files

- `src/main.cpp` — ESP32 firmware, display rendering, Wi-Fi ও HTTP routes
- `src/desk_scenes.cpp`, `src/desk_scenes.h` — অতিরিক্ত scene ও animation
- `src/web_ui.h` — browser control panel
- `src/wifi_local.example.h` — Wi-Fi config template
- `platformio.ini` — PlatformIO board, framework ও library settings

## Troubleshooting

- Display ফাঁকা থাকলে power, SDA/SCL wiring, I²C address এবং OLED-এর controller model যাচাই করুন।
- Wi-Fi compile error এলে `src/wifi_local.h` তৈরি করে SSID/password দিন।
- Upload error হলে USB data cable ব্যবহার করুন, `esp32-s3-devkitc-1` board নির্বাচন করুন, এবং সঠিক serial port বাছুন।
- Serial monitor-এর baud rate `115200` রাখুন।
