/* ============================================================
 *  实验：交通灯（流水灯）+ TM1637 倒计时 + 外部中断紧急控制
 *  北京交通大学 电子信息工程学院 大学生创新活动中心
 * ------------------------------------------------------------
 *  接线
 *    红灯        -> D7
 *    黄灯        -> D8
 *    绿灯        -> D9
 *    TM1637 CLK  -> D5
 *    TM1637 DIO  -> D3
 *    TM1637 VCC  -> 5V
 *    TM1637 GND  -> GND
 *    紧急控制导线：D2 --- 导线 --- GND
 *      · 插上导线（D2 被拉低）-> 进入紧急状态：红灯常亮，倒计时冻结并闪烁
 *      · 拔掉导线（内部上拉拉高）-> 恢复正常运行
 *
 *  功能
 *    1. 交通灯循环：绿灯 8s（最后 3s 闪烁）-> 黄灯 3s -> 红灯 8s
 *    2. TM1637 四位数字管实时显示当前相位剩余秒数
 *    3. D2 电平变化触发外部中断，实现紧急控制（拔插导线）
 *    4. 紧急控制时通过串口持续输出状态（9600 波特率）
 *
 *  依赖库：TM1637（Fred.Chu / Seeed Grove 4-Digit Display 库）
 *    #include <TM1637.h>
 *    常用接口：init()、set(亮度)、display(位, 数字)、display(数组)、
 *              clearDisplay()、point(POINT_OFF)
 *    数码管某一位写 0x7f 表示该位熄灭（本库的约定）
 *
 *  串口监视器：9600 baud
 * ============================================================ */

#include <TM1637.h>

/* ---------------- 引脚定义 ---------------- */
const uint8_t PIN_RED = 7;   // 红灯
const uint8_t PIN_YEL = 8;   // 黄灯
const uint8_t PIN_GRN = 9;   // 绿灯

const uint8_t PIN_CLK = 5;   // TM1637 CLK
const uint8_t PIN_DIO = 4;   // TM1637 DIO

const uint8_t PIN_EMG = 2;   // 紧急控制：接 GND 的导线（INT0）

/* ---------------- 配时（单位：秒，可自行修改） ---------------- */
const uint16_t T_GREEN  = 8;   // 绿灯总时长
const uint16_t T_BLINK  = 3;   // 绿灯最后几秒闪烁（须 <= T_GREEN）
const uint16_t T_YELLOW = 3;   // 黄灯时长
const uint16_t T_RED    = 8;   // 红灯时长

/* ---------------- 全局对象与状态 ---------------- */
TM1637 tm1637(PIN_CLK, PIN_DIO);

enum Phase : uint8_t { PH_GREEN, PH_YELLOW, PH_RED };

Phase    phase      = PH_GREEN;
uint32_t phaseStart = 0;        // 当前相位开始时刻（ms）
uint16_t phaseDur   = T_GREEN;  // 当前相位总时长（s）
int      lastShown  = -1;       // 上次写入数码管的数字，避免重复刷新

volatile bool emgEvent = false; // 中断服务程序只置位，主循环处理
bool     emergency = false;     // 当前是否处于紧急状态
uint16_t emgRemain = 0;         // 进入紧急时冻结的剩余秒数
uint32_t emgStart  = 0;         // 进入紧急状态的时刻
uint32_t lastPrint = 0;         // 上次串口打印时刻（紧急状态）
uint32_t lastStatus = 0;        // 上次串口打印时刻（正常运行）
uint32_t lastBlink = 0;         // 紧急状态数码管闪烁计时
bool     blinkOn   = true;      // 紧急状态数码管闪烁相位

const int8_t BLANK = 0x7f;      // 本库约定：0x7f = 该位不显示

/* ---------------- 数码管显示 ---------------- */
/* 把 0~9999 右对齐显示在 4 位数码管上，高位熄灭 */
void showNumber(uint16_t value) {
  int8_t buf[4] = {BLANK, BLANK, BLANK, BLANK};
  int8_t i = 3;
  uint16_t v = value;
  do {
    buf[i] = (int8_t)(v % 10);
    v /= 10;
    i--;
  } while (v > 0 && i >= 0);
  tm1637.display(buf);          // 一次写 4 位，ADDR_AUTO 模式
}

/* ---------------- 基础输出控制 ---------------- */
void allOff() {
  digitalWrite(PIN_RED, LOW);
  digitalWrite(PIN_YEL, LOW);
  digitalWrite(PIN_GRN, LOW);
}

void printPhase(Phase p) {
  switch (p) {
    case PH_GREEN:  Serial.print(F("绿灯")); break;
    case PH_YELLOW: Serial.print(F("黄灯")); break;
    case PH_RED:    Serial.print(F("红灯")); break;
  }
}

/* 开始一个新相位：切换灯、重置计时、数码管立即刷新 */
void startPhase(Phase p) {
  phase      = p;
  phaseStart = millis();
  lastShown  = -1;

  allOff();
  switch (p) {
    case PH_GREEN:  phaseDur = T_GREEN;  digitalWrite(PIN_GRN, HIGH); break;
    case PH_YELLOW: phaseDur = T_YELLOW; digitalWrite(PIN_YEL, HIGH); break;
    case PH_RED:    phaseDur = T_RED;    digitalWrite(PIN_RED, HIGH); break;
  }

  Serial.print(F("[相位] "));
  printPhase(p);
  Serial.print(F(" "));
  Serial.print(phaseDur);
  Serial.println(F(" s"));
}

/* 当前相位剩余秒数（向上取整） */
uint16_t remainSeconds() {
  uint32_t elapsed = millis() - phaseStart;
  uint32_t total   = (uint32_t)phaseDur * 1000UL;
  if (elapsed >= total) return 0;
  return (uint16_t)((total - elapsed + 999UL) / 1000UL);
}

/* ---------------- 紧急状态 ---------------- */
void enterEmergency() {
  emergency = true;
  emgStart  = millis();
  lastPrint = millis();
  lastBlink = millis();
  blinkOn   = true;
  emgRemain = remainSeconds();   // 冻结倒计时

  allOff();
  digitalWrite(PIN_RED, HIGH);   // 红灯常亮
  showNumber(emgRemain);         // 显示冻结的剩余秒数

  Serial.print(F("!!! 紧急控制：D2 已接 GND，红灯常亮，倒计时冻结在 "));
  Serial.print(emgRemain);
  Serial.println(F(" s"));
}

void exitEmergency() {
  emergency = false;
  Serial.println(F(">>> 紧急解除：导线已拔掉，恢复正常交通灯"));
  startPhase(PH_GREEN);          // 从绿灯重新开始一个完整周期
}

/* 中断服务程序：越短越好，只置标志位 */
void onEmgChange() {
  emgEvent = true;
}

/* ---------------- 正常运行逻辑 ---------------- */
void runNormal() {
  uint16_t remain = remainSeconds();

  // 驱动灯
  switch (phase) {
    case PH_GREEN:
      if (remain <= T_BLINK) {                       // 绿灯最后几秒闪烁
        digitalWrite(PIN_GRN, ((millis() - phaseStart) / 250 % 2 == 0) ? HIGH : LOW);
      } else {
        digitalWrite(PIN_GRN, HIGH);
      }
      break;
    case PH_YELLOW:
      digitalWrite(PIN_YEL, HIGH);
      break;
    case PH_RED:
      digitalWrite(PIN_RED, HIGH);
      break;
  }

  // 数码管倒计时（只在数字变化时刷新，减少闪烁）
  if ((int)remain != lastShown) {
    lastShown = (int)remain;
    showNumber(remain);
  }

  // 串口每 1 秒报一次运行状态（同时便于确认程序没卡死）
  if (millis() - lastStatus >= 1000) {
    lastStatus = millis();
    Serial.print(F("[运行] "));
    printPhase(phase);
    Serial.print(F(" 剩余 "));
    Serial.print(remain);
    Serial.println(F(" s"));
  }

  // 相位结束 -> 切换到下一相位
  if (remain == 0 && millis() - phaseStart >= (uint32_t)phaseDur * 1000UL) {
    if (phase == PH_GREEN)       startPhase(PH_YELLOW);
    else if (phase == PH_YELLOW) startPhase(PH_RED);
    else                         startPhase(PH_GREEN);
  }
}

/* ---------------- 紧急状态逻辑 ---------------- */
void runEmergency() {
  // 确保红灯亮、黄绿灯灭
  digitalWrite(PIN_RED, HIGH);
  digitalWrite(PIN_YEL, LOW);
  digitalWrite(PIN_GRN, LOW);

  // 冻结的秒数每 500ms 闪一次，提示倒计时已暂停
  if (millis() - lastBlink >= 500) {
    lastBlink += 500;
    blinkOn = !blinkOn;
    if (blinkOn) showNumber(emgRemain);
    else         tm1637.clearDisplay();
  }

  // 串口每 2 秒报告一次紧急状态
  if (millis() - lastPrint >= 2000) {
    lastPrint = millis();
    Serial.print(F("[紧急] 红灯常亮，已持续 "));
    Serial.print((millis() - emgStart) / 1000);
    Serial.println(F(" s（拔掉 D2-GND 导线即可恢复）"));
  }
}

/* 处理 D2 的电平变化（消抖后确认是插上还是拔掉） */
void handleEmergencyPin() {
  if (!emgEvent) return;
  emgEvent = false;

  delay(30);                                   // 软件消抖
  bool isLow = (digitalRead(PIN_EMG) == LOW);  // LOW = 导线插上

  if (isLow == emergency) return;              // 只是抖动，状态没变

  if (isLow) enterEmergency();
  else       exitEmergency();
}

/* ---------------- Arduino 入口 ---------------- */
void setup() {
  // 先把串口打开并打印启动信息：万一后面 TM1637 初始化卡住，
  // 串口至少能看到卡在哪一步（这个库写数据时会死等 ACK，没有超时）。
  Serial.begin(9600);
  Serial.println(F("=== 交通灯实验启动 ==="));

  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YEL, OUTPUT);
  pinMode(PIN_GRN, OUTPUT);
  pinMode(PIN_EMG, INPUT_PULLUP);   // 内部上拉：悬空为 HIGH，接 GND 为 LOW

  allOff();

  Serial.println(F("初始化 TM1637 ..."));
  // 注意：本库的 _PointFlag 未在构造函数中初始化，
  // 必须先调用 point() 再刷新数码管，否则冒号可能乱亮。
  tm1637.set(BRIGHT_TYPICAL);       // 亮度 0~7
  tm1637.point(POINT_OFF);
  tm1637.init();                    // 清屏
  Serial.println(F("TM1637 初始化完成"));

  Serial.println(F("绿灯8s(末3s闪烁) -> 黄灯3s -> 红灯8s"));

  // D2 -> INT0，电平变化即触发（插上和拔掉都能响应）
  attachInterrupt(digitalPinToInterrupt(PIN_EMG), onEmgChange, CHANGE);

  // 上电时如果导线已经插着，直接进入紧急状态
  if (digitalRead(PIN_EMG) == LOW) enterEmergency();
  else                             startPhase(PH_GREEN);
}

void loop() {
  handleEmergencyPin();

  if (emergency) runEmergency();
  else           runNormal();
}
