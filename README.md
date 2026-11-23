# arduino-blink-demo

Arduino UNO 实验代码仓库。目前包含 **DHT11 温湿度与酷热指数** 示例；`blink` 示例可在此基础上补充。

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
```

格式：

```
Group:<组号>Humidity: <h>%  Temperature: <t>°C <f>°F  Heat index: <hic>°C <hif>°F
```

- `h`：相对湿度（%）
- `t` / `f`：摄氏 / 华氏温度
- `hic` / `hif`：摄氏 / 华氏酷热指数

实测截图：

![串口输出](images/serial-monitor.png)

### 说明

- 读数失败时输出 `Failed to read from DHT sensor!` 并跳过本次循环。
- 原始示例来自 ladyada（public domain），本仓库增加了组号与热指数输出。

## 许可

代码基于 public domain 示例修改，可自由使用。
