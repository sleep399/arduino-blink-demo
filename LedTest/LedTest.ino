/*
 * LedTest.ino  --  LED 引脚扫描 / 硬件自检
 *
 * 用途：灯不亮时，用它把 2~13 号脚逐个点亮，串口会打印当前脚号。
 *       看灯在哪一步亮，就知道线实际插在哪个脚上。
 *
 * 用法：
 *   1. 上传本程序，打开「工具 → 串口监视器」，波特率 9600。
 *   2. 盯住 LED。每一步先 HIGH 1 秒、再 LOW 1 秒。
 *   3. 记下让灯亮起来的那一行脚号，写回 BreathingLED.ino 的 LED_PIN。
 *
 * 三种结果的含义：
 *   - 某一步 HIGH 时亮        → 线就插在这个脚，正常
 *   - 某一步 LOW 时反而亮     → LED 接反了（或接成了 5V→LED→引脚）
 *   - 24 秒全程不亮           → 硬件没通，见 docs/breathing-led-troubleshooting.md
 */

const uint8_t PINS[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
const uint8_t PIN_COUNT = sizeof(PINS) / sizeof(PINS[0]);

void setup() {
  Serial.begin(9600);
  delay(800);                       // 等串口监视器打开

  // 第 0 步：板载 L 灯闪 3 下 —— 证明程序确实在跑
  pinMode(LED_BUILTIN, OUTPUT);
  for (uint8_t i = 0; i < 3; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(150);
    digitalWrite(LED_BUILTIN, LOW);
    delay(150);
  }

  Serial.println(F(""));
  Serial.println(F("===== LED 引脚扫描开始 ====="));
  Serial.println(F("板载 L 灯已闪 3 下：说明程序在跑、上传成功"));
  Serial.println(F("盯住 LED，记下让它亮起来的那一行脚号"));
  Serial.println(F(""));

  for (uint8_t i = 0; i < PIN_COUNT; i++) {
    uint8_t p = PINS[i];
    pinMode(p, OUTPUT);

    Serial.print(F("引脚 "));
    Serial.print(p);
    Serial.println(F("  ->  HIGH（常亮 1 秒）"));
    digitalWrite(p, HIGH);
    delay(1000);
    digitalWrite(p, LOW);
    delay(300);

    Serial.print(F("引脚 "));
    Serial.print(p);
    Serial.println(F("  ->  LOW（若此时才亮，说明 LED 接反了）"));
    delay(700);

    pinMode(p, INPUT);              // 测完恢复高阻，避免影响下一个
  }

  Serial.println(F(""));
  Serial.println(F("===== 扫描结束：若全程不亮，看 docs/breathing-led-troubleshooting.md ====="));
}

void loop() {
  // 扫描完成后不停慢闪板载灯，表示程序还活着
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}
