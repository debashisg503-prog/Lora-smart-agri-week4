#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

constexpr int PIN_SOIL_ADC        = 34;
constexpr int PIN_DHT             = 4;
constexpr int PIN_LCD_BL_GATE     = 25;
constexpr int PIN_RELAY_CH1       = 27;
constexpr int PIN_RELAY_CH2       = 16;

constexpr int LORA_NSS            = 5;
constexpr int LORA_RST            = 14;
constexpr int LORA_DIO0           = 26;
constexpr long LORA_FREQ_HZ       = 433E6;

constexpr uint64_t SLEEP_DURATION_US = 15ULL * 60ULL * 1000000ULL;
constexpr float SOIL_DRY_THRESHOLD_PCT = 30.0f;
constexpr float SOIL_WET_HYSTERESIS_PCT = 36.0f;
constexpr unsigned long RELAY_STAGGER_MS = 150;

DHT dht(PIN_DHT, DHT11);
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct TelemetrySample {
  float soilMoisturePct;
  float temperatureC;
  float humidityPct;
  uint8_t spreadingFactor;
  int txPowerDbm;
  bool pumpActive;
};

float readCalibratedSoilMoisturePct() {
  const int DRY_RAW = 2850;
  const int WET_RAW = 1150;
  const int SAMPLES = 16;

  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(PIN_SOIL_ADC);
    delay(5);
  }
  float avgRaw = static_cast<float>(sum) / SAMPLES;
  float pct = 100.0f * (DRY_RAW - avgRaw) / static_cast<float>(DRY_RAW - WET_RAW);
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

uint8_t selectAdaptiveSpreadingFactor(int lastRssi, float lastSnr) {
  if (lastRssi == 0) return 9;
  if (lastRssi > -95 && lastSnr > 2.0f) return 7;
  if (lastRssi > -105 && lastSnr > -3.0f) return 9;
  if (lastRssi > -114 && lastSnr > -8.0f) return 10;
  return 12;
}

void applyStaggeredIrrigationControl(float soilPct) {
  static bool ch1State = false;
  static bool ch2State = false;

  bool targetCh1 = (soilPct < SOIL_DRY_THRESHOLD_PCT) ? true :
                   (soilPct > SOIL_WET_HYSTERESIS_PCT ? false : ch1State);
  bool targetCh2 = (soilPct < (SOIL_DRY_THRESHOLD_PCT - 5.0f)) ? true :
                   (soilPct > SOIL_WET_HYSTERESIS_PCT ? false : ch2State);

  if (targetCh1 != ch1State) {
    digitalWrite(PIN_RELAY_CH1, targetCh1 ? HIGH : LOW);
    ch1State = targetCh1;
    delay(RELAY_STAGGER_MS);
  }
  if (targetCh2 != ch2State) {
    digitalWrite(PIN_RELAY_CH2, targetCh2 ? HIGH : LOW);
    ch2State = targetCh2;
    delay(RELAY_STAGGER_MS);
  }
}

void transmitLoRaPacket(const TelemetrySample& s) {
  LoRa.setSpreadingFactor(s.spreadingFactor);
  LoRa.setTxPower(s.txPowerDbm, PA_OUTPUT_PA_BOOST_PIN);

  LoRa.beginPacket();
  LoRa.print("SOIL:");
  LoRa.print(s.soilMoisturePct, 1);
  LoRa.print(",T:");
  LoRa.print(s.temperatureC, 1);
  LoRa.print(",H:");
  LoRa.print(s.humidityPct, 1);
  LoRa.print(",SF:");
  LoRa.print(s.spreadingFactor);
  LoRa.print(",PUMP:");
  LoRa.print(s.pumpActive ? 1 : 0);
  LoRa.endPacket();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LCD_BL_GATE, OUTPUT);
  pinMode(PIN_RELAY_CH1, OUTPUT);
  pinMode(PIN_RELAY_CH2, OUTPUT);
  digitalWrite(PIN_LCD_BL_GATE, LOW);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  dht.begin();

  LoRa.setPins(LORA_NSS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ_HZ)) {
    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);
    esp_deep_sleep_start();
  }
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  TelemetrySample sample{};
  sample.soilMoisturePct = readCalibratedSoilMoisturePct();
  sample.temperatureC = dht.readTemperature();
  sample.humidityPct = dht.readHumidity();
  if (isnan(sample.temperatureC)) sample.temperatureC = 28.0f;
  if (isnan(sample.humidityPct)) sample.humidityPct = 60.0f;

  applyStaggeredIrrigationControl(sample.soilMoisturePct);
  sample.pumpActive = (digitalRead(PIN_RELAY_CH1) == HIGH || digitalRead(PIN_RELAY_CH2) == HIGH);

  int lastRssi = LoRa.packetRssi();
  float lastSnr = LoRa.packetSnr();
  sample.spreadingFactor = selectAdaptiveSpreadingFactor(lastRssi, lastSnr);
  sample.txPowerDbm = (sample.spreadingFactor >= 10) ? 17 : 14;

  transmitLoRaPacket(sample);

  LoRa.sleep();
  delay(50);

  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);
  esp_deep_sleep_start();
}

void loop() {
}
