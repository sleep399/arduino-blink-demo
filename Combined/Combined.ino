#include <Wire.h>       
#include <RTClib.h>     
#include <DHT.h>        
#include <TM1637.h>     

#define DHTPIN   2
#define DHTTYPE  DHT11
#define LED_PIN  LED_BUILTIN   // 板载 L 灯 = D13
#define CLK_PIN  10
#define DIO_PIN  9
#define GROUP_NUM   70                        
const char GROUP_FULL[] = "24301070+24301073";

const float TEMP_COLD = 20.0, TEMP_HOT = 35.0;
const unsigned long BLINK_SLOW = 1000, BLINK_FAST = 100;
// --------------------------------------
DHT dht(DHTPIN, DHTTYPE);
RTC_DS1307 rtc;
TM1637 tm1637(CLK_PIN, DIO_PIN);
int lastMinute = -1;
int lastSecond = -1;
bool pointOn = true;
unsigned long lastReadMs = 0;
unsigned long lastBlinkMs = 0;
unsigned long blinkInterval = BLINK_SLOW;
bool ledState = false;

float lastH = NAN, lastT = NAN;
void print2(int v) {
  if (v < 10) Serial.print('0');
  Serial.print(v);
}
void showGroupMinute(int minute) {
  tm1637.display(0, (int8_t)(GROUP_NUM / 10));
  tm1637.display(1, (int8_t)(GROUP_NUM % 10));
  tm1637.display(2, (int8_t)(minute / 10));
  tm1637.display(3, (int8_t)(minute % 10));
}
void setup() {
  Serial.begin(9600);
  // 串口输出的第一行就是组号
  Serial.println(F("UNO + DS1307 + DHT11 + TM1637"));
  Serial.print(F("Group:"));
  Serial.println(GROUP_FULL);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  dht.begin();
  if (!rtc.begin()) {
    Serial.println(F("Couldn't find RTC"));
    while (1);
  }
  if (!rtc.isrunning()) {
    Serial.println(F("RTC is NOT running, set to compile time"));
   
  }
  tm1637.init();
  tm1637.set(BRIGHT_TYPICAL);
  tm1637.point(POINT_ON);
  
  for (int8_t i = 0; i < 4; i++) tm1637.display(i, 8);
  delay(1000);
  DateTime now = rtc.now();
  showGroupMinute(now.minute());
  lastMinute = now.minute();
}
void loop() {
  unsigned long nowMs = millis();
  DateTime now = rtc.now();
 
  if (now.minute() != lastMinute) {
    lastMinute = now.minute();
    showGroupMinute(lastMinute);
  }
  if (now.second() != lastSecond) {
    lastSecond = now.second();
    pointOn = !pointOn;
    tm1637.point(pointOn ? POINT_ON : POINT_OFF);
  }
  
  if (nowMs - lastReadMs >= 2000) {
    lastReadMs = nowMs;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      Serial.println(F("Failed to read from DHT sensor!"));
    } else {
      lastH = h;
      lastT = t;
      float hic = dht.computeHeatIndex(t, h, false);
      updateBlinkInterval(t);
     
      Serial.print(F("Group:"));
      Serial.print(GROUP_FULL);
      Serial.print(F("  "));
      Serial.print(now.year());  Serial.print('-');
      print2(now.month());       Serial.print('-');
      print2(now.day());         Serial.print(' ');
      print2(now.hour());        Serial.print(':');
      print2(now.minute());      Serial.print(':');
      print2(now.second());
      Serial.print(F("  Humidity: "));  Serial.print(h);
      Serial.print(F("%  Temperature: ")); Serial.print(t);
      Serial.print(F("C  Heat index: "));  Serial.print(hic);
      Serial.print(F("C  LED interval: ")); Serial.print(blinkInterval);
      Serial.println(F(" ms"));
    }
  }
  
  if (nowMs - lastBlinkMs >= blinkInterval) {
    lastBlinkMs = nowMs;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}

void updateBlinkInterval(float tempC) {
  float clamped = constrain(tempC, TEMP_COLD, TEMP_HOT);
  blinkInterval = (unsigned long)map(
      (long)(clamped * 10.0),
      (long)(TEMP_COLD * 10.0),
      (long)(TEMP_HOT * 10.0),
      (long)BLINK_SLOW,
      (long)BLINK_FAST);
}