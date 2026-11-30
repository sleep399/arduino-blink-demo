/*
 * BreathingLED.ino  --  呼吸灯（PWM 渐变）
 *
 * 硬件接线：
 *   Arduino UNO 数字引脚 9  ──> LED 长脚（正极 / 阳极）
 *   LED 短脚（负极 / 阴极） ──> 220Ω ~ 1kΩ 电阻 ──> GND
 *
 * 关键点：必须用带 PWM 的数字引脚，UNO 上丝印带 "~" 的是：
 *   3, 5, 6, 9, 10, 11
 * 接到别的脚上 analogWrite() 只能输出高/低两档，灯只会常亮或闪，不会渐变。
 *
 * 原理：analogWrite(pin, 0~255) 输出不同占空比的方波，LED 的平均亮度随之变化；
 *       亮度沿余弦曲线走 0 → 255 → 0，两端变化慢、中间快，人眼看到的就是“呼吸”。
 *
 * 调试不亮时先看 docs/breathing-led-troubleshooting.md，
 * 或者直接上传 LedTest/LedTest.ino 让板子自己报告线插在哪个脚。
 */

const uint8_t LED_PIN = 9;       // PWM 引脚（3/5/6/9/10/11 之一）
const uint16_t PERIOD_MS = 3000; // 一次完整呼吸（变亮+变暗）的时长，毫秒
const uint8_t STEP_MS = 4;       // 亮度刷新间隔，越小越顺滑

uint32_t lastUpdate = 0;         // 上次刷新的 millis()
uint16_t phaseMs = 0;            // 当前处在呼吸周期的第几毫秒

void setup() {
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);       // 上电先全灭，避免突然亮起
}

/**
 * 计算某一时刻的亮度值（余弦曲线，比线性变化更像真实呼吸）
 * @param t      当前时刻，单位 ms，范围 0 ~ period
 * @param period 一个呼吸周期，单位 ms
 * @return       0~255 的 PWM 值
 */
uint8_t breathValue(uint16_t t, uint16_t period) {
  float phase = 2.0 * PI * (float)t / (float)period; // 0 ~ 2π
  float s = 0.5 - 0.5 * cos(phase);                  // 0 → 1 → 0，两端平滑
  return (uint8_t)(s * 255.0 + 0.5);                 // 四舍五入到 0~255
}

void loop() {
  // 用 millis() 推进，不用 delay()，loop 里还能腾出手做别的事
  uint32_t now = millis();
  uint32_t dt = now - lastUpdate;
  if (dt >= STEP_MS) {
    lastUpdate = now;
    phaseMs = (phaseMs + dt) % PERIOD_MS;            // 用真实经过时间推进，不累计误差
    analogWrite(LED_PIN, breathValue(phaseMs, PERIOD_MS));
  }
}

/* ---------------------------------------------------------------
 * 调参备忘
 *
 * 呼吸快慢     改 PERIOD_MS（2000 更急促，5000 更舒缓）
 * 顺滑程度     改 STEP_MS（4 已足够，越小越费 CPU）
 * 亮度范围     在 analogWrite 外面套一层：
 *                uint8_t v = breathValue(phaseMs, PERIOD_MS);
 *                analogWrite(LED_PIN, map(v, 0, 255, 38, 255));   // 只用到 15%~100%
 *
 * 如果想要最直白的写法，可以不用 millis()，把 loop() 换成：
 *   for (uint16_t t = 0; t < PERIOD_MS; t += STEP_MS) {
 *     analogWrite(LED_PIN, breathValue(t, PERIOD_MS));
 *     delay(STEP_MS);
 *   }
 * 效果一样，只是 delay() 期间干不了别的。
 * --------------------------------------------------------------- */
