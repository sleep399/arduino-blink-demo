// Example testing sketch for various DHT humidity/temperature sensors
// Written by ladyada, public domain
//
// 改动（实验扩展）：板载 LED 随温度变化改变闪烁频率
//   - 温度越高，闪烁越快：20°C 及以下约 0.5 Hz，35°C 及以上约 5 Hz
//   - 温度取整行读数中的摄氏度 t，线性映射到闪烁间隔
//   - 传感器读取（2s 一次）与 LED 闪烁互不阻塞，闪烁节拍用 millis() 控制
//
// REQUIRES the following Arduino libraries:
// - DHT Sensor Library: https://github.com/adafruit/DHT-sensor-library
// - Adafruit Unified Sensor Lib: https://github.com/adafruit/Adafruit_Sensor

#include "DHT.h"

#define DHTPIN 2     // Digital pin connected to the DHT sensor
// Feather HUZZAH ESP8266 note: use pins 3, 4, 5, 12, 13 or 14 --
// Pin 15 can work but DHT must be disconnected during program upload.

// Uncomment whatever type you're using!
#define DHTTYPE DHT11   // DHT 11
//#define DHTTYPE DHT22   // DHT 22  (AM2302), AM2321
//#define DHTTYPE DHT21   // DHT 21 (AM2301)

// 指示灯引脚：默认用 UNO 板载 LED（D13）。
// 想外接 LED 就把下面改成 8（LED 正极 → D8 串 220Ω，负极 → GND）。
#define LED_PIN LED_BUILTIN
//#define LED_PIN 8

// 温度 → 闪烁间隔的映射区间与端点
const float TEMP_COLD   = 20.0;   // 该温度及以下：最慢
const float TEMP_HOT    = 35.0;   // 该温度及以上：最快
const unsigned long BLINK_SLOW = 1000;  // 最慢：1000 ms 翻转一次 → 约 0.5 Hz
const unsigned long BLINK_FAST = 100;   // 最快： 100 ms 翻转一次 → 约 5 Hz

// Connect pin 1 (on the left) of the sensor to +5V
// NOTE: If using a board with 3.3V logic like an Arduino Due connect pin 1
// to 3.3V instead of 5V!
// Connect pin 2 of the sensor to whatever your DHTPIN is
// Connect pin 4 (on the right) of the sensor to GROUND
// Connect a 10K resistor from pin 2 (data) to pin 1 (power) of the sensor

// Initialize DHT sensor.
// Note that older versions of this library took an optional third parameter to
// tweak the timings for faster processors.  This parameter is no longer needed
// as the current DHT reading algorithm adjusts itself to work on faster procs.
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastReadMs  = 0;              // 上次读取传感器的时刻
unsigned long lastBlinkMs = 0;              // 上次翻转 LED 的时刻
unsigned long blinkInterval = BLINK_SLOW;   // 当前闪烁半周期（ms）
bool ledState = false;                      // 当前 LED 电平

// 把温度映射成闪烁间隔：越热越短
void updateBlinkInterval(float tempC) {
  // 先把温度限制在映射区间内，避免超范围时闪烁异常
  float clamped = constrain(tempC, TEMP_COLD, TEMP_HOT);
  blinkInterval = (unsigned long)map(
      (long)(clamped * 10.0),      // 放大 10 倍，保留 0.1°C 分辨率
      (long)(TEMP_COLD * 10.0),
      (long)(TEMP_HOT * 10.0),
      (long)BLINK_SLOW,
      (long)BLINK_FAST);
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("DHTxx test!"));

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  dht.begin();
}

void loop() {
  unsigned long now = millis();

  // ---- 每 2 秒读一次传感器（DHT11 采样本身较慢）----
  if (now - lastReadMs >= 2000) {
    lastReadMs = now;

    // Reading temperature or humidity takes about 250 milliseconds!
    // Sensor readings may also be up to 2 seconds 'old' (its a very slow sensor)
    float h = dht.readHumidity();
    // Read temperature as Celsius (the default)
    float t = dht.readTemperature();
    // Read temperature as Fahrenheit (isFahrenheit = true)
    float f = dht.readTemperature(true);

    // Check if any reads failed and exit early (to try again).
    if (isnan(h) || isnan(t) || isnan(f)) {
      Serial.println(F("Failed to read from DHT sensor!"));
      // 读失败时保持上一次的闪烁节拍，不中断指示
    } else {
      // Compute heat index in Fahrenheit (the default)
      float hif = dht.computeHeatIndex(f, h);
      // Compute heat index in Celsius (isFahreheit = false)
      float hic = dht.computeHeatIndex(t, h, false);

      // 按温度更新闪烁频率
      updateBlinkInterval(t);

      Serial.print(F("Group:24301070+24301073"));

      Serial.print(F("Humidity: "));
      Serial.print(h);
      Serial.print(F("%  Temperature: "));
      Serial.print(t);
      Serial.print(F("°C "));
      Serial.print(f);
      Serial.print(F("°F  Heat index: "));
      Serial.print(hic);
      Serial.print(F("°C "));
      Serial.print(hif);
      Serial.println(F("°F"));

      // 闪烁参数单独一行，保留上面实验要求的输出格式不变
      Serial.print(F("LED: interval "));
      Serial.print(blinkInterval);
      Serial.print(F(" ms  ~"));
      Serial.print(1000.0 / (2.0 * blinkInterval), 2);
      Serial.println(F(" Hz"));
    }
  }

  // ---- LED 闪烁：不受传感器读取阻塞 ----
  if (now - lastBlinkMs >= blinkInterval) {
    lastBlinkMs = now;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}
