# LoRa-Enabled Smart Agriculture Node — Week 4 Performance & Optimization Study

## Overview
This repository accompanies the **Yuva Intern — Week 4 Task: Performance Evaluation & Optimization Study** for a **LoRa-Enabled Smart Agriculture Hardware Node** built around:
- **ESP32 Dual-Core Microcontroller** (240 MHz, 3.3V logic, ADC1, SPI, I2C, GPIO)
- **LoRa Ra-02 (SX1278, 433 MHz)** sub-GHz transceiver (SF7-SF12, BW 125 kHz)
- **Capacitive Soil Moisture Sensor v2.0** (analog voltage readout)
- **DHT11** temperature and relative humidity sensor
- **16x2 I2C LCD Display (PCF8574)** for local field diagnostics
- **4-Channel Relay Actuation Driver** for irrigation control

## Key Optimizations
1. **Adaptive Spreading Factor (SF7-SF12):** Avoids locking SF12 on short/moderate links, lowering air-time and RF transmit energy while stepping up SF/TX power when RSSI/SNR margin tightens.
2. **Power Rail & Thermal Management:** Uses a high-efficiency buck converter for the 3.3V rail, bulk/decoupling capacitors near RF/MCU pins, and staggered relay switching (with flyback/opto-isolation) to reduce voltage sag and heat rise.
3. **Sensor & Duty-Cycle Optimization:** Applies multi-sample filtering/ADC calibration, gates the LCD backlight, and uses deep sleep between scheduled/threshold-triggered telemetry cycles.
