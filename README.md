# arduino-blink-demo

Arduino UNO 实验代码仓库。包含 **DHT11 温湿度与酷热指数** 示例（用板载 LED **按温度改变闪烁频率**，温度越高闪得越快），以及 **PWM 呼吸灯** 示例和配套的 **LED 引脚扫描自检工具**。

## 目录结构

```
.
├── BreathingLED/
│   └── BreathingLED.ino       # 呼吸灯：PWM 余弦渐变（见下方同名小节）
├── Combined/
│   └── Combined.ino           # 合并版：DHT11 + RTC + TM1637 数码管 + 温度控制闪烁
├── DHTtester/
│   └── DHTtester.ino          # 温湿度 + 酷热指数 sketch（Arduino IDE 可直接打开）
├── LedTest/
│   └── LedTest.ino            # LED 引脚扫描 / 硬件自检（灯不亮时先跑它）
├── docs/
│   └── breathing-led-troubleshooting.md   # 呼吸灯不亮的排查顺序
├── images/
│   ├── serial-monitor.png     # 串口监视器实测截图
│   └── led-polarity-and-test.png          # LED 极性 + 最小验证电路
├── .gitignore
└── README.md
```

## DHTtester：DHT11 温湿度与酷热指数

基于 Adafruit DHT 库的示例，扩展了实验要求的串口输出格式（组号 + 湿度 / 摄氏温度 / 华氏温度 / 酷热指数）。

### 硬件接线

| Arduino UNO | DHT11 |
| --- | --- |
| 5V | 引脚 1（VCC） |
| D2 | 引脚 2（DATA） |
| GND | 引脚 4（GND） |

D2 与 5V 之间接 10 kΩ 上拉电阻。

LED 默认用 UNO 板载的 D13（`LED_BUILTIN`），无需额外接线；若要外接 LED，把代码里的 `#define LED_PIN LED_BUILTIN` 换成 `#define LED_PIN 8`，LED 正极经 220 Ω 接 D8、负极接 GND。

### 温度 → 闪烁频率

温度读数每 2 秒更新一次，闪烁间隔按摄氏度线性映射，温度越高间隔越短：

| 温度 | 翻转间隔 | 闪烁频率 |
| --- | --- | --- |
| ≤ 20 °C | 1000 ms | 约 0.5 Hz |
| 25 °C | 700 ms | 约 0.71 Hz |
| 30 °C | 400 ms | 约 1.25 Hz |
| 35 °C 及以上 | 100 ms | 约 5 Hz |

- 超出 20–35 °C 区间时按端点值处理（`constrain`），不会出现熄灯或狂闪。
- 闪烁用 `millis()` 计时，与 2 秒一次的传感器读取互不阻塞，读数失败时保持上一次的节拍。
- 想改灵敏度和速度，调 `TEMP_COLD` / `TEMP_HOT` 与 `BLINK_SLOW` / `BLINK_FAST` 四个常量即可。

### 依赖库

- [DHT sensor library](https://github.com/adafruit/DHT-sensor-library)
- [Adafruit Unified Sensor](https://github.com/adafruit/Adafruit_Sensor)

Arduino IDE → 工具 → 管理库，搜索并安装以上两个库。

### 使用

1. Arduino IDE 打开 `DHTtester/DHTtester.ino`
2. 选择开发板 `Arduino UNO` 与对应串口
3. 上传后打开串口监视器，波特率 **9600**

### 串口输出

每 2 秒一行：

```
Group:24301070+24301073Humidity: 10.00%  Temperature: 26.10°C 78.98°F  Heat index: 25.03°C 77.05°F
LED: interval 580 ms  ~0.86 Hz
```

第二行是当前闪烁参数，单独输出，实验要求的 `Group:...` 格式保持不变。

格式：

```
Group:<组号>Humidity: <h>%  Temperature: <t>°C <f>°F  Heat index: <hic>°C <hif>°F
LED: interval <ms> ms  ~<freq> Hz
```

- `h`：相对湿度（%）
- `t` / `f`：摄氏 / 华氏温度
- `hic` / `hif`：摄氏 / 华氏酷热指数

实测截图：

![串口输出](images/serial-monitor.png)

### 说明

- 读数失败时输出 `Failed to read from DHT sensor!`，本次不更新温度与闪烁频率，但 LED 继续按上次节拍闪。
- 原始示例来自 ladyada（public domain），本仓库增加了组号、热指数输出与温度控制闪烁。

## BreathingLED：呼吸灯（PWM 渐变）

用 `analogWrite()` 输出不同占空比的方波，让 LED 的亮度沿 **余弦曲线** 走 0 → 255 → 0，
两端变化慢、中间快，看起来就像在「呼吸」，比线性的匀速变化自然得多。

### 硬件接线

| Arduino UNO | 元件 |
| --- | --- |
| D9（PWM） | LED 长脚（正极） |
| — | LED 短脚（负极）→ 220 Ω ~ 1 kΩ 电阻 |
| GND | 电阻另一端 |

LED 两脚要**跨过面包板中间的凹槽**插，否则两脚落在同一个 5 孔组里会被短路，灯永远不亮。

### 必须是 PWM 引脚

UNO 上丝印带 `~` 的才是 PWM 脚：**3、5、6、9、10、11**。
插在 0、1、2、4、7、8、12、13 上，`analogWrite()` 只能给出高/低两档，灯只会常亮或闪。

默认用 D9；若改用别的脚，只改一行 `const uint8_t LED_PIN = 9;`。

> 注意：`Combined/Combined.ino` 里 TM1637 数码管占用了 D9（DIO）和 D10（CLK），
> 如果以后要把呼吸灯合并进那份代码，请换到 3、5、6、11 号脚。

### 参数

| 常量 | 默认 | 作用 |
| --- | --- | --- |
| `LED_PIN` | 9 | PWM 引脚号 |
| `PERIOD_MS` | 3000 | 一次完整呼吸（变亮 + 变暗）的时长；2000 更急促，5000 更舒缓 |
| `STEP_MS` | 4 | 亮度刷新间隔，越小越顺滑 |

亮度范围也能限制，例如只用到 15%~100%（暗的那头不至于全黑）：

```cpp
uint8_t v = breathValue(phaseMs, PERIOD_MS);
analogWrite(LED_PIN, map(v, 0, 255, 38, 255));
```

### 实现要点

- 亮度由 `breathValue(t, period)` 计算：`0.5 - 0.5 * cos(2πt/T)`，正好在 0 和 255 两端导数为 0，所以不会有生硬的拐点。
- 用 `millis()` 推进计时，**不用 `delay()`**，`loop()` 里还能同时干别的事（比如读传感器）；`dt` 用真实经过时间累加，不会越跑越慢。
- 如果想要最直白的写法，代码末尾的注释给了等价的 `for + delay()` 版本，效果一样。

### 灯不亮怎么办

先上传 `LedTest/LedTest.ino`，它会逐个点亮 2~13 号脚并在串口打印脚号——灯在哪一行亮，线就插在哪个脚。
完整排查顺序见 [docs/breathing-led-troubleshooting.md](docs/breathing-led-troubleshooting.md)。

![LED 极性与最小验证电路](images/led-polarity-and-test.png)

## LedTest：LED 引脚扫描自检

灯不亮时最费时间的就是「到底是脚号错、极性反，还是线没通」。这个 sketch 把 2~13 号脚逐个 HIGH 1 秒、LOW 1 秒，
串口同步打印脚号，用 24 秒就能确定线实际插在哪个脚。

| 现象 | 结论 |
| --- | --- |
| 某个脚号 HIGH 时亮 | 线就在这个脚，改 `LED_PIN` 即可 |
| 某个脚号 LOW 时反而亮 | LED 接反了，转 180° 重插 |
| 全程不亮但板载 L 灯在闪 | 程序没问题，故障在 LED 支路，按排查文档走 |

上传后打开串口监视器，波特率 **9600**。

## 许可

代码基于 public domain 示例修改，可自由使用。

## TrafficLight（交通灯：TM1637 倒计时 + 外部中断紧急控制）

`TrafficLight/TrafficLight.ino` 实现实验内容 3：UNO 驱动红/黄/绿三灯循环，TM1637 四位数码管显示当前相位倒计时，D2 用一根导线接 GND 触发外部中断实现紧急控制，串口实时输出状态。

### 硬件接线

| Arduino UNO | 元件 / 引脚 |
| --- | --- |
| D7 | 红灯（串联 220 Ω 到 GND） |
| D8 | 黄灯（串联 220 Ω 到 GND） |
| D9 | 绿灯（串联 220 Ω 到 GND） |
| D5 | TM1637 CLK |
| D3 | TM1637 DIO |
| 5V | TM1637 VCC |
| GND | TM1637 GND |
| D2 | 紧急控制导线，另一端接 GND |

D2 使用内部上拉：导线悬空时为高电平，插到 GND 时被拉低。

### 运行逻辑

- 绿灯 8 s（最后 3 s 闪烁）→ 黄灯 3 s → 红灯 8 s，循环
- 数码管右对齐显示当前相位剩余秒数
- D2 电平变化触发 INT0 中断，中断服务程序只置标志位，消抖与状态切换在主循环完成
- 插上导线：红灯常亮，倒计时冻结并每 500 ms 闪烁一次，串口每 2 s 输出紧急状态
- 拔掉导线：从绿灯重新开始一个完整周期

### 串口输出（9600）

```
=== 交通灯实验启动 ===
初始化 TM1637 ...
TM1637 初始化完成
[相位] 绿灯 8 s
[运行] 绿灯 剩余 8 s
...
!!! 紧急控制：D2 已接 GND，红灯常亮，倒计时冻结在 4 s
[紧急] 红灯常亮，已持续 2 s（拔掉 D2-GND 导线即可恢复）
```

### 依赖库

- `TM1637`（Fred.Chu / Seeed Grove 4-Digit Display），Arduino IDE 库管理器中搜索 `TM1637` 安装，头文件为 `#include <TM1637.h>`

### 可调参数

文件顶部的 `T_GREEN` / `T_BLINK` / `T_YELLOW` / `T_RED` 四个常量（单位：秒）。

### 注意

该库写数据时会一直等待 TM1637 的 ACK，没有超时。如果数码管未供电或 CLK/DIO 接反，`tm1637.init()` 会卡在 `setup()` 里；程序已把 `Serial.begin()` 放在最前面，串口停在 `初始化 TM1637 ...` 就说明是接线问题。
