#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#define _LCD_TYPE 1
#include <LCD_1602_RUS_ALL.h>
#define ONBOARD_LED 2
#include "time.h"
#include "Adafruit_SHT31.h"
#include <WiFi.h>
#include <BH1750.h>
#include <string>


int count = 0;
int mon_status = 0;
int rele_count_1 = 1;
int rele_count_2 = 0;
volatile bool fanState = true;
volatile unsigned long lastPressTime = 0;

const long gmt_time = 5 * 3600; 
const char* utc_time = "pool.ntp.org";
const int day_time = 0;
const char* daysOfWeek[7] = {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};

const int SOIL_PIN_1 = 32; //влажность почвы 1
const int SOIL_PIN_2 = 33; //влажность почвы 2
const int RELAY_PIN_1 = 18; //реле вход 1
const int RELAY_PIN_2 = 19; //реле вход 2
const int BOOT_PIN_user = 0; //кнопка BOOT на плате

const char* ssid = "Galaxy S24 FE Yaroslav";
const char* pass_ssid = "ba7n28s1@hh";

LCD_1602_RUS lcd(0x27, 16, 2); //Монитор
BH1750 lightMeter1(0x23); //Свет 1
BH1750 lightMeter2(0x5C); //Свет 2 (c ADDR + VIN)
Adafruit_SHT31 sht31 = Adafruit_SHT31(); //температура воздуха

void IRAM_ATTR onBootButtonPress() {
  unsigned long now = millis();
  if (now - lastPressTime > 250) {
    fanState = !fanState;
    digitalWrite(RELAY_PIN_1, fanState ? HIGH : LOW);
    lastPressTime = now;
  }
}
void secTimer() {
  if (count == 0) {
      digitalWrite(ONBOARD_LED, HIGH);
      Serial.println("Diod on");
      count = 1;
    } else { 
      digitalWrite(ONBOARD_LED, LOW);
      Serial.println("Diod off");
      count = 0;
    }
    delay(1000);
}

void checkI2C() {
  byte count_i2c = 0;
  std::string i2c_temp = "0x";
  for (byte i = 1; i < 127; i++) {
    Wire.beginTransmission(i);
    if (Wire.endTransmission() == 0) {
      Serial.print("Devices: 0x");
      if (i < 16) Serial.print("0");
      Serial.println(i, HEX);
      count_i2c++;
    }
  }
  delay(5000);
}
void tempSetup() {
  if (!sht31.begin(0x44)) {
    Serial.println("SHT3x not detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик temp");
    lcd.setCursor(0, 1);
    lcd.print("нe oбнapужeн!");
    delay(2000);
  } else {
    Serial.println("SHT3x detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик temp");
    lcd.setCursor(0, 1);
    lcd.print("oбнaружeн");
    delay(2000);
  }
}
void lightSetup() {
  if (lightMeter1.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("GY-302 (NOT ADDR) detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик cвeтa 1");
    lcd.setCursor(0, 1);
    lcd.print("oбнaружeн");
    delay(2000);
  } else {
    Serial.println("GY-302 (NOT ADDR) not detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик cвeтa 1");
    lcd.setCursor(0, 1);
    lcd.print("нe нaйдeн!");
    delay(2000);
  } if (lightMeter2.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("GY-302 (ADDR) detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик cвeтa 2");
    lcd.setCursor(0, 1);
    lcd.print("oбнaружeн");
    delay(2000);
  } else {
    Serial.println("GY-302 (ADDR) not detected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Дaтчик cвeтa 2");
    lcd.setCursor(0, 1);
    lcd.print("нe нaйдeн!");
    delay(2000);
  }
}
void monitorSetup() {
  Wire.beginTransmission(0x27);
  byte err_monitor = Wire.endTransmission();

  if (err_monitor == 0) {
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Диcплeй");
    lcd.setCursor(0, 1);
    lcd.print("oбнaружeн");
    Serial.println("\nDisplay detected!");
    delay(2000);
  } else {
    Serial.println("\nDisplay not detected!");
    delay(2000);
  }
}
void wifiSetup() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Пoдключeниe");
  lcd.setCursor(0, 1);
  lcd.print("к Wi-Fi...");
  Serial.print("Connect to Wi-Fi");

  WiFi.begin(ssid, pass_ssid);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    if (count == 0) {
      digitalWrite(ONBOARD_LED, HIGH);
      Serial.println("Diod on");
      count = 1;
    } else { 
      digitalWrite(ONBOARD_LED, LOW);
      Serial.println("Diod off");
      count = 0;
    }
    delay(200);
  }

  Serial.println("\nWi-Fi connected. Sync");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Wi-Fi OK!");
  lcd.setCursor(0, 1);
  lcd.print("Cинxpoнизaция...");
  delay(2000);
}
void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pinMode(BOOT_PIN_user, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BOOT_PIN_user), onBootButtonPress, FALLING);

  checkI2C(); 
  monitorSetup();

  pinMode(ONBOARD_LED, OUTPUT); //подключение датчиков влажности почвы
  pinMode(SOIL_PIN_1, INPUT);
  pinMode(SOIL_PIN_2, INPUT);
  delay(1000);

  digitalWrite(RELAY_PIN_1, HIGH); //запуск реле
  digitalWrite(RELAY_PIN_2, LOW);
  pinMode(RELAY_PIN_1, OUTPUT);
  pinMode(RELAY_PIN_2, OUTPUT);
  delay(1000);

  lightSetup();
  tempSetup();

  wifiSetup();
  configTime(gmt_time, day_time, utc_time);
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    delay(500);
  }
}

void rele() {
  if (rele_count_2 == 0) {
    Serial.println("RELE 2 ON");
    digitalWrite(RELAY_PIN_2, HIGH);
    rele_count_2 = 1;
  } else {
    Serial.println("RELE 2 OFF");
    digitalWrite(RELAY_PIN_2, LOW);
    rele_count_2 = 0;
  }
}
void temp() {
  float temp = sht31.readTemperature();
  std::string temp_temp = "Teмп.: " + std::to_string(temp) + " *C";
  const char* temp_str = temp_temp.c_str();
  float hum = sht31.readHumidity();
  std::string hum_temp = "Влaжн.: " + std::to_string(hum) + " %";
  const char* hum_str = hum_temp.c_str();

  if (!isnan(temp)) {
    Serial.print("Temp: ");
    Serial.print(temp, 1);
    Serial.print(" *C\n");
    Serial.print("Humidity: ");
    Serial.print(hum, 1);
    Serial.println(" %");
    lcd.setCursor(0, 0);
    lcd.print(temp_str);
    lcd.setCursor(0, 1);
    lcd.print(hum_str);
  } else {
    Serial.println("Error SHT31!");
    lcd.setCursor(0, 0);
    lcd.print("Oшибкa дaтчикa  ");
    lcd.setCursor(0, 1);
    lcd.print("тeмпepaтуpы!    ");
  }
}
void humidity_grace() {
  int rawValue_1 = analogRead(SOIL_PIN_1);
  std::string raw_plus1 = std::to_string(rawValue_1);
  const char* raw_ch1 = raw_plus1.c_str();

  int rawValue_2 = analogRead(SOIL_PIN_2);
  std::string raw_plus2 = std::to_string(rawValue_2);
  const char* raw_ch2 = raw_plus2.c_str();

  if (rawValue_1 <= 0) {
    Serial.println("Humidity 1 not work!");
    lcd.setCursor(0, 0);
    lcd.print("Bлaж. 1 нe paб  ");
  } else {
    Serial.print("Humidity 1: ");
    Serial.println(rawValue_1);
    lcd.setCursor(0, 0);
    lcd.print("Bлaж. 1: ");
    lcd.print(raw_ch1);
  } if (rawValue_2 <= 0) {
    Serial.println("Humidity 2 not work!");
    lcd.setCursor(0, 1);
    lcd.print("Bлaж. 2 нe paб  ");
  } else {
    Serial.print("Humidity 2: ");
    Serial.println(rawValue_2);
    lcd.setCursor(0, 1);
    lcd.print("Bлaж. 2: ");
    lcd.print(raw_ch2);
  }
}
void time() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    lcd.setCursor(0, 0);
    lcd.print("Oшибкa вpeмeни  ");
    Serial.println("Time error");
    delay(1000);
  } else {
    char dateBuffer[16];
    strftime(dateBuffer, sizeof(dateBuffer), "%d.%m.%Y", &timeinfo);
    char timeBuffer[16];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo);
    lcd.setCursor(0, 0);
    lcd.print(dateBuffer);
    lcd.print(" ");
    lcd.print(daysOfWeek[timeinfo.tm_wday]);
    lcd.setCursor(0, 1);
    lcd.print("Вpeмя: ");
    lcd.print(timeBuffer);
  }
}
void light() {
  float lux1 = lightMeter1.readLightLevel();
  std::string lux_plus1 = std::to_string(lux1);
  const char* lux_ch1 = lux_plus1.c_str();

  float lux2 = lightMeter2.readLightLevel();
  std::string lux_plus2 = std::to_string(lux2);
  const char* lux_ch2 = lux_plus2.c_str();

  if (lux1 < 0) {
    Serial.println("GY-302 (NOT ADDR) not work!");
    lcd.setCursor(0, 0);
    lcd.print("Свет 1 не раб  ");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Уpoвeнь 1: ");
    lcd.print(lux_ch1);
  } if (lux2 < 0) {
    Serial.println("GY-302 (ADDR) not work!");
    lcd.setCursor(0, 1);
    lcd.print("Свет 2 не раб  ");
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Уpoвeнь 2: ");
    lcd.print(lux_ch2);
  }
}
void loop() {
  lcd.clear();
  for (int i = 0; i < 5; i++) {
    time();
    secTimer();
  }

  lcd.clear();
  for (int i = 0; i < 5; i++) {
    light();
    secTimer();
  } rele();

  lcd.clear();
  for (int i = 0; i < 5; i++) {
    temp();
    secTimer();
  }

  lcd.clear();
  for (int i = 0; i < 5; i++) {
    humidity_grace();
    secTimer();
  } rele();
}