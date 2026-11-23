# arduino-blink-demo

Arduino UNO 实验代码仓库。目前包含 **DHT11 温湿度与酷热指数** 示例，并用板载 LED **按温度改变闪烁频率**（温度越高闪得越快）。

## 目录结构

```
.
├── DHTtester/
│   └── DHTtester.ino      # 温湿度 + 酷热指数 sketch（Arduino IDE 可直接打开）
├── images/
│   └── serial-monitor.png # 串口监视器实测截图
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

## 许可

代码基于 public domain 示例修改，可自由使用。
