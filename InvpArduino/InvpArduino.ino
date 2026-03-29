/**
 * Revision Header
 * Version format: release/major/minor
 * Current version: 1.0.2 (1/0/2)
 *
 * Overview:
 * - Controls CS43198 DAC and CP2615 reset sequencing on Arduino Leonardo.
 * - Defines CS43198 register addresses and bit masks used for configuration.
 * - Provides I2C helper calls and codec initialization flow for audio setup.
 *
 * Release Information:
 * - 1.1.0 | Date: 2/19/2026
 *   - Rolled runtime configuration path back toward 1.0.0 behavior.
 *   - Removed experiment-mode overrides and experiment CLI from active code.
 *   - Restored fixed ASP slot/payload path and PCM_PATH_CTRL1 = 0xEC in init.
 *   - Removed boot/loop experiment sampling to avoid periodic I2C reads during playback.
 *
 * - 1.0.1 | Date: 2/17/2026
 *   - Added boot-time experiment capture + CLI dump workflow for delayed debug access.
 *   - Added experiment modes for baseline, no-auto-mute, and optional 24-bit ASP override.
 *   - Documented experiment behavior/interpretation in-code for future troubleshooting.
 *   - Rolled boot default back to stable no_auto-mute mode (easy rollback preserved).
 *
 * - 1.0.0 | Date: 2/13/2026
 *   - Initial release of DAC reset/control and codec configuration logic.
 */

#include <Arduino.h>
#include <Wire.h>

// Hardware pins (Arduino pin numbers) - Arduino Leonardo mapping.
static const uint8_t PIN_DAC_RESETN = 4;   // PD4 / 25 (active low)
static const uint8_t PIN_CP2615_RESETN = 6; // PD7 / 27 (active low)

// I2C address (7-bit).
static const uint8_t DAC_I2C_ADDR = 0x30;

// --- CS43198 register addresses (24-bit) ---
static const uint32_t REG_DEVICE_ID_AB = 0x010000;
static const uint32_t REG_DEVICE_ID_CD = 0x010001;
static const uint32_t REG_DEVICE_ID_E = 0x010002;
static const uint32_t REG_POWER_DOWN = 0x020000;
static const uint32_t REG_CRYSTAL_SETTING = 0x020052;
static const uint32_t REG_SYSTEM_CLOCKING = 0x010006;
static const uint32_t REG_SERIAL_PORT_SAMPLE_RATE = 0x01000B;
static const uint32_t REG_SERIAL_PORT_SAMPLE_BITS = 0x01000C;
static const uint32_t REG_PAD_INTERFACE_CFG = 0x01000D;
static const uint32_t REG_POPFREE_1 = 0x010010;
static const uint32_t REG_POPFREE_2 = 0x080032;
static const uint32_t REG_ASP_CLOCK_CFG = 0x040018;
static const uint32_t REG_ASP_FRAME_CFG = 0x040019;
static const uint32_t REG_ASP_LCHI_LSB = 0x040014;
static const uint32_t REG_ASP_LCHI_MSB = 0x040015;
static const uint32_t REG_ASP_LCPR_LSB = 0x040016;
static const uint32_t REG_ASP_LCPR_MSB = 0x040017;
static const uint32_t REG_ASP_RX_CH1_LOC = 0x050000;
static const uint32_t REG_ASP_RX_CH2_LOC = 0x050001;
static const uint32_t REG_ASP_RX_CH1_SIZE_EN = 0x05000A;
static const uint32_t REG_ASP_RX_CH2_SIZE_EN = 0x05000B;
static const uint32_t REG_ANALOG_OUT_CTRL1 = 0x080000;
static const uint32_t REG_CLASS_H_CTRL = 0x0B0000;
static const uint32_t REG_PCM_FILTER_OPTION = 0x090000;
static const uint32_t REG_PCM_VOL_B = 0x090001;
static const uint32_t REG_PCM_VOL_A = 0x090002;
static const uint32_t REG_PCM_PATH_CTRL1 = 0x090003;
static const uint32_t REG_PCM_PATH_CTRL2 = 0x090004;
static const uint32_t REG_INT_STATUS1 = 0x0F0000;
static const uint32_t REG_INT_STATUS2 = 0x0F0001;
static const uint32_t REG_INT_MASK1 = 0x0F0010;
 
// --- Bit masks (known) ---
static const uint8_t PDN_XSP = (1u << 7);
static const uint8_t PDN_ASP = (1u << 6);
static const uint8_t PDN_DSDIF = (1u << 5);
static const uint8_t PDN_HP = (1u << 4);
static const uint8_t PDN_XTAL = (1u << 3);
static const uint8_t PDN_PLL = (1u << 2);
static const uint8_t PDN_CLKOUT = (1u << 1);

static const uint8_t INT_XTAL_READY_MASK = (1u << 4);
static const uint8_t INT_MASK_XTAL_READY = (1u << 4);
static const uint8_t INT_MASK_XTAL_ERROR = (1u << 3);

// Control port control byte (Table 4-13): SIZE=00 (8-bit), INCR=0.
static const uint8_t CP_CTRL_8BIT = 0x00;

// --- Configuration defaults (adjust to match the CP2615 output format) ---
// Measured SCLK count is 24 per LRCK half (48 per frame), so use 24-bit slots.
static const uint8_t ASP_SLOT_BITS = 32;    // ASP_SPSIZE (slot width)
static const uint8_t ASP_PAYLOAD_BITS = 32; // ASP_RX_CHn_RES (payload width)
static const uint8_t ASP_CHANNELS = 2;      // stereo I2S
static const uint8_t ASP_CHANNEL_OFFSET_SCLK = 0; // SCLK periods from LRCK edge to first valid data
static const bool ASP_SCLK_INVERTED = true;
static const bool ASP_LRCK_INVERTED = false;
static const bool ASP_IS_MASTER = false;
static const uint8_t ASP_SAMPLE_RATE_CODE = 0x02; // 0x01: 44.1 kHz, 0x02: 48 kHz
static const bool MCLK_INT_24_576 = true;
static const uint8_t MCLK_SRC_DIRECT = 0x00; // direct XTAL

// --- Click debug matrix (compile-time toggles) ---
// Defaults preserve 1.0.2 runtime behavior.
//
// Matrix axis A:
//   false -> PCM_PATH_CTRL1 = 0xEC (auto-mute enabled, current default)
//   true  -> PCM_PATH_CTRL1 = 0xE0 (auto-mute disabled)
static const bool MATRIX_PCM_NO_AMUTE = false;
//
// Matrix axis B:
//   false -> keep ASP_SCLK_INVERTED as-is (current default = true)
//   true  -> flip ASP_SCLK_INVERTED for A/B timing test
static const bool MATRIX_FLIP_SCLK_POLARITY = false;
//
// Matrix axis C:
//   false -> keep configured ASP slot width (current default = 32)
//   true  -> force ASP slot width to 24 bits
static const bool MATRIX_FORCE_SLOT_24 = false;
//
// Matrix axis D:
//   false -> keep configured ASP payload width (current default = 32)
//   true  -> force ASP payload width to 24 bits
static const bool MATRIX_FORCE_PAYLOAD_24 = false;
//
// Matrix axis E:
//   false -> keep ASP_LRCK_INVERTED as-is (current default = false)
//   true  -> flip ASP_LRCK_INVERTED for A/B timing test
static const bool MATRIX_FLIP_LRCLK_POLARITY = false;

static const uint8_t XTAL_IBIAS_CODE = 0x04; // example bias strength
static const uint8_t DEFAULT_OUT_FS_CODE = 0x02; // OUT_FS=10 (1.41 Vrms)
static const bool DEFAULT_PLUS1DB = false;
static const bool DEFAULT_HV_EN = false;
static const uint8_t DEFAULT_PCM_VOL_0P5DB = 0x00; // -12 dB (0.5 dB steps) ~1 Vpp with 1.41 Vrms FS

static const uint8_t INIT_RETRY_COUNT = 3;
static const uint16_t INIT_RETRY_DELAY_MS = 50;
static bool dacInitialized = false;
static const uint16_t SERIAL_WAIT_MS = 250;

// ASP register field masks/values (from datasheet).
static const uint8_t ASP_SPSIZE_32 = 0x00;
static const uint8_t ASP_SPSIZE_24 = 0x01;
static const uint8_t ASP_SPSIZE_16 = 0x02;
static const uint8_t ASP_SPSIZE_8 = 0x03;

static const uint8_t ASP_RX_RES_8 = 0x00;
static const uint8_t ASP_RX_RES_16 = 0x01;
static const uint8_t ASP_RX_RES_24 = 0x02;
static const uint8_t ASP_RX_RES_32 = 0x03;

static const uint8_t ASP_CLK_SCPOL_IN = (1u << 2);
static const uint8_t ASP_CLK_LCPOL_IN = (1u << 0);

static const uint8_t ASP_FRAME_5050 = (1u << 3);
static const uint8_t ASP_FSD_1_0 = 0x02;

static const uint8_t ASP_RX_AP = (1u << 3);
static const uint8_t ASP_RX_EN = (1u << 2);

static const uint8_t CLASS_H_HV_EN = (1u << 1);

// --- I2C helpers (24-bit register address) ---
static bool writeReg(uint32_t addr, uint8_t value) {
  Wire.beginTransmission(DAC_I2C_ADDR);
  Wire.write((uint8_t)((addr >> 16) & 0xFF));
  Wire.write((uint8_t)((addr >> 8) & 0xFF));
  Wire.write((uint8_t)(addr & 0xFF));
  Wire.write(CP_CTRL_8BIT);
  Wire.write(value);
  return (Wire.endTransmission() == 0);
}

static bool readReg(uint32_t addr, uint8_t &value) {
  Wire.beginTransmission(DAC_I2C_ADDR);
  Wire.write((uint8_t)((addr >> 16) & 0xFF));
  Wire.write((uint8_t)((addr >> 8) & 0xFF));
  Wire.write((uint8_t)(addr & 0xFF));
  Wire.write(CP_CTRL_8BIT);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((int)DAC_I2C_ADDR, 1) != 1) {
    return false;
  }
  value = Wire.read();
  return true;
}

static bool updateReg(uint32_t addr, uint8_t value, uint8_t mask) {
  if (mask == 0xFF) {
    return writeReg(addr, value);
  }
  uint8_t cur = 0;
  if (!readReg(addr, cur)) {
    return false;
  }
  uint8_t next = (cur & ~mask) | (value & mask);
  return writeReg(addr, next);
}

static void printReg(const char *name, uint32_t addr) {
  uint8_t val = 0;
  Serial.print(name);
  Serial.print(F(" "));
  if (readReg(addr, val)) {
    Serial.print(F("0x"));
    Serial.println(val, HEX);
  } else {
    Serial.println(F("read fail"));
  }
}

static uint8_t selectedPcmPathCtrl1() {
  return MATRIX_PCM_NO_AMUTE ? 0xE0 : 0xEC;
}

static bool selectedSclkInverted() {
  return MATRIX_FLIP_SCLK_POLARITY ? !ASP_SCLK_INVERTED : ASP_SCLK_INVERTED;
}

static uint8_t selectedAspSlotBits() {
  return MATRIX_FORCE_SLOT_24 ? 24 : ASP_SLOT_BITS;
}

static uint8_t selectedAspPayloadBits() {
  return MATRIX_FORCE_PAYLOAD_24 ? 24 : ASP_PAYLOAD_BITS;
}

static bool selectedLrclkInverted() {
  return MATRIX_FLIP_LRCLK_POLARITY ? !ASP_LRCK_INVERTED : ASP_LRCK_INVERTED;
}

// --- DAC control ---
static void resetDac() {
  pinMode(PIN_DAC_RESETN, OUTPUT);
  digitalWrite(PIN_DAC_RESETN, LOW);
  delay(2);
  digitalWrite(PIN_DAC_RESETN, HIGH);
  delay(2);
}

static bool waitForXtalReady(uint32_t timeoutMs) {
  if (INT_XTAL_READY_MASK == 0) {
    return true; // mask not defined yet; skip polling
  }
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    uint8_t st = 0;
    if (readReg(REG_INT_STATUS1, st)) {
      if (st & INT_XTAL_READY_MASK) {
        return true;
      }
    }
    delay(1);
  }
  return false;
}

static bool setOutFs(bool hvEnable, bool plus1db, uint8_t outFsCode) {
  // Must update OUT_FS while PDN_HP=1
  if (!updateReg(REG_POWER_DOWN, PDN_HP, PDN_HP)) {
    return false;
  }
  uint8_t outfsValue = (uint8_t)((outFsCode & 0x03) << 4);
  if (plus1db) {
    outfsValue |= 0x01;
  }
  if (!updateReg(REG_ANALOG_OUT_CTRL1, outfsValue, (uint8_t)((0x03 << 4) | 0x01))) {
    return false;
  }
  uint8_t hvValue = hvEnable ? CLASS_H_HV_EN : 0x00;
  if (!updateReg(REG_CLASS_H_CTRL, hvValue, CLASS_H_HV_EN)) {
    return false;
  }
  // Leave PDN_HP asserted; caller should clear when ready.
  return true;
}

static bool configureAspI2SSlave() {
  bool ok = true;
  const uint8_t aspSlotBits = selectedAspSlotBits();
  const uint8_t aspPayloadBits = selectedAspPayloadBits();
  uint8_t aspSampleCode = ASP_SPSIZE_24;
  if (aspSlotBits == 32) {
    aspSampleCode = ASP_SPSIZE_32;
  } else if (aspSlotBits == 16) {
    aspSampleCode = ASP_SPSIZE_16;
  } else if (aspSlotBits == 8) {
    aspSampleCode = ASP_SPSIZE_8;
  }

  uint8_t aspResCode = ASP_RX_RES_24;
  if (aspPayloadBits == 32) {
    aspResCode = ASP_RX_RES_32;
  } else if (aspPayloadBits == 16) {
    aspResCode = ASP_RX_RES_16;
  } else if (aspPayloadBits == 8) {
    aspResCode = ASP_RX_RES_8;
  }

  uint8_t aspClockCfg = 0x00; // slave, normal polarities
  if (selectedSclkInverted()) {
    aspClockCfg |= ASP_CLK_SCPOL_IN;
  }
  if (selectedLrclkInverted()) {
    aspClockCfg |= ASP_CLK_LCPOL_IN;
  }
  uint8_t aspFrameCfg = (uint8_t)(ASP_FRAME_5050 | ASP_FSD_1_0); // I2S uses 1 SCLK delay
  uint8_t ch1Loc = ASP_CHANNEL_OFFSET_SCLK;
  uint8_t ch2Loc = ASP_CHANNEL_OFFSET_SCLK;
  uint8_t ch1SizeEn = (uint8_t)(ASP_RX_EN | aspResCode); // AP=0 (LRCK low)
  uint8_t ch2SizeEn = (uint8_t)(ASP_RX_AP | ASP_RX_EN | aspResCode); // AP=1 (LRCK high)
  uint16_t sclkPerFrame = (uint16_t)aspSlotBits * ASP_CHANNELS;
  uint16_t lcpR = (uint16_t)(sclkPerFrame - 1u);
  uint16_t lchi = (uint16_t)((sclkPerFrame / 2u) - 1u);

  ok &= writeReg(REG_SERIAL_PORT_SAMPLE_RATE, (uint8_t)(ASP_SAMPLE_RATE_CODE & 0x0F));
  ok &= updateReg(REG_SERIAL_PORT_SAMPLE_BITS, aspSampleCode, 0x03);
  ok &= writeReg(REG_ASP_CLOCK_CFG, aspClockCfg);
  ok &= writeReg(REG_ASP_FRAME_CFG, aspFrameCfg);
  ok &= writeReg(REG_ASP_LCHI_LSB, (uint8_t)(lchi & 0xFF));
  ok &= writeReg(REG_ASP_LCHI_MSB, (uint8_t)((lchi >> 8) & 0xFF));
  ok &= writeReg(REG_ASP_LCPR_LSB, (uint8_t)(lcpR & 0xFF));
  ok &= writeReg(REG_ASP_LCPR_MSB, (uint8_t)((lcpR >> 8) & 0xFF));
  ok &= writeReg(REG_ASP_RX_CH1_LOC, ch1Loc);
  ok &= writeReg(REG_ASP_RX_CH2_LOC, ch2Loc);
  ok &= writeReg(REG_ASP_RX_CH1_SIZE_EN, ch1SizeEn);
  ok &= writeReg(REG_ASP_RX_CH2_SIZE_EN, ch2SizeEn);
  return ok;
}

static bool initCs43198() {
  bool ok = true;
  const uint8_t pcmPathCtrl1 = selectedPcmPathCtrl1();
  Serial.println(F("init: start"));
  Serial.print(F("cfg pcm_path1=0x"));
  Serial.print(pcmPathCtrl1, HEX);
  Serial.print(F(" slot="));
  Serial.print(selectedAspSlotBits());
  Serial.print(F(" payload="));
  Serial.print(selectedAspPayloadBits());
  Serial.print(F(" sclk_inv="));
  Serial.print(selectedSclkInverted() ? F("1") : F("0"));
  Serial.print(F(" lrclk_inv="));
  Serial.println(selectedLrclkInverted() ? F("1") : F("0"));

  // Step 3/4: Configure XTAL bias current strength
  bool stepOk = updateReg(REG_CRYSTAL_SETTING, XTAL_IBIAS_CODE, 0x07);
  ok &= stepOk;
  Serial.println(stepOk ? F("xtal bias ok") : F("xtal bias fail"));
  printReg("CRYSTAL_SETTING", REG_CRYSTAL_SETTING);

  // Step 5: Clear interrupt status
  uint8_t dummy = 0;
  readReg(REG_INT_STATUS1, dummy);
  readReg(REG_INT_STATUS2, dummy);
  printReg("INT_STATUS1", REG_INT_STATUS1);
  printReg("INT_STATUS2", REG_INT_STATUS2);

  // Step 6: Enable XTAL interrupts (unmask XTAL_READY/XTAL_ERROR)
  stepOk = updateReg(REG_INT_MASK1, 0x00, (uint8_t)(INT_MASK_XTAL_READY | INT_MASK_XTAL_ERROR));
  ok &= stepOk;
  Serial.println(stepOk ? F("int mask xtal ok") : F("int mask xtal fail"));
  printReg("INT_MASK1", REG_INT_MASK1);

  // Step 7: Start XTAL while keeping other blocks powered down.
  uint8_t pdnMask = (uint8_t)(PDN_XSP | PDN_ASP | PDN_DSDIF | PDN_HP | PDN_PLL | PDN_CLKOUT | PDN_XTAL);
  uint8_t pdnValue = (uint8_t)(PDN_XSP | PDN_ASP | PDN_DSDIF | PDN_HP | PDN_PLL | PDN_CLKOUT);
  stepOk = updateReg(REG_POWER_DOWN, pdnValue, pdnMask);
  ok &= stepOk;
  Serial.println(stepOk ? F("pdn start xtal ok") : F("pdn start xtal fail"));
  printReg("POWER_DOWN", REG_POWER_DOWN);

  // Step 8-18: Configure ASP for I2S slave and RX mapping
  stepOk = configureAspI2SSlave();
  ok &= stepOk;
  Serial.println(stepOk ? F("asp config ok") : F("asp config fail"));
  printReg("ASP_CLOCK_CFG", REG_ASP_CLOCK_CFG);
  printReg("ASP_FRAME_CFG", REG_ASP_FRAME_CFG);
  printReg("ASP_LCHI_LSB", REG_ASP_LCHI_LSB);
  printReg("ASP_LCHI_MSB", REG_ASP_LCHI_MSB);
  printReg("ASP_LCPR_LSB", REG_ASP_LCPR_LSB);
  printReg("ASP_LCPR_MSB", REG_ASP_LCPR_MSB);
  printReg("ASP_CH1_LOC", REG_ASP_RX_CH1_LOC);
  printReg("ASP_CH2_LOC", REG_ASP_RX_CH2_LOC);
  printReg("ASP_CH1_SIZE_EN", REG_ASP_RX_CH1_SIZE_EN);
  printReg("ASP_CH2_SIZE_EN", REG_ASP_RX_CH2_SIZE_EN);

  // Step 19-23: Configure PCM filter, volumes, and path control
  stepOk = writeReg(REG_PCM_FILTER_OPTION, 0x02);
  ok &= stepOk;
  Serial.println(stepOk ? F("pcm filter ok") : F("pcm filter fail"));
  printReg("PCM_FILTER", REG_PCM_FILTER_OPTION);

  stepOk = writeReg(REG_PCM_VOL_B, DEFAULT_PCM_VOL_0P5DB);
  ok &= stepOk;
  Serial.println(stepOk ? F("pcm vol b ok") : F("pcm vol b fail"));
  stepOk = writeReg(REG_PCM_VOL_A, DEFAULT_PCM_VOL_0P5DB);
  ok &= stepOk;
  Serial.println(stepOk ? F("pcm vol a ok") : F("pcm vol a fail"));
  printReg("PCM_VOL_A", REG_PCM_VOL_A);
  printReg("PCM_VOL_B", REG_PCM_VOL_B);

  stepOk = writeReg(REG_PCM_PATH_CTRL1, pcmPathCtrl1);
  ok &= stepOk;
  Serial.println(stepOk ? F("pcm path1 ok") : F("pcm path1 fail"));
  stepOk = writeReg(REG_PCM_PATH_CTRL2, 0x00);
  ok &= stepOk;
  Serial.println(stepOk ? F("pcm path2 ok") : F("pcm path2 fail"));
  printReg("PCM_PATH1", REG_PCM_PATH_CTRL1);
  printReg("PCM_PATH2", REG_PCM_PATH_CTRL2);

  // Step 24-26: Apply analog defaults while output is powered down
  stepOk = setOutFs(DEFAULT_HV_EN, DEFAULT_PLUS1DB, DEFAULT_OUT_FS_CODE);
  ok &= stepOk;
  Serial.println(stepOk ? F("out fs ok") : F("out fs fail"));
  printReg("ANALOG_OUT_CTRL1", REG_ANALOG_OUT_CTRL1);
  printReg("CLASS_H_CTRL", REG_CLASS_H_CTRL);
  printReg("POWER_DOWN", REG_POWER_DOWN);

  // Step 30: Clear interrupt status before waiting for XTAL_READY.
  readReg(REG_INT_STATUS1, dummy);
  readReg(REG_INT_STATUS2, dummy);
  printReg("INT_STATUS1", REG_INT_STATUS1);
  printReg("INT_STATUS2", REG_INT_STATUS2);

  // Step 33: Wait for XTAL_READY.
  stepOk = waitForXtalReady(200);
  ok &= stepOk;
  Serial.println(stepOk ? F("xtal ready ok") : F("xtal ready timeout"));
  printReg("INT_STATUS1", REG_INT_STATUS1);

  // Step 34: Switch MCLK source to XTAL.
  uint8_t sysClockCfg = (uint8_t)((MCLK_INT_24_576 ? 0x00 : (1u << 2)) | (MCLK_SRC_DIRECT & 0x03));
  stepOk = writeReg(REG_SYSTEM_CLOCKING, sysClockCfg);
  ok &= stepOk;
  Serial.println(stepOk ? F("sys clock ok") : F("sys clock fail"));
  printReg("SYSTEM_CLOCK", REG_SYSTEM_CLOCKING);

  // Step 35: Wait at least 150 us.
  delayMicroseconds(150);

  // Step 36: Enable ASP clocks (master mode only).
  if (ASP_IS_MASTER) {
    stepOk = writeReg(REG_PAD_INTERFACE_CFG, 0x02);
    ok &= stepOk;
    Serial.println(stepOk ? F("pad cfg ok") : F("pad cfg fail"));
    printReg("PAD_CFG", REG_PAD_INTERFACE_CFG);
  } else {
    Serial.println(F("pad cfg skip (ASP slave)"));
  }

  // Step 37: Ensure interface + output are powered down before pop-free sequence.
  stepOk = updateReg(REG_POWER_DOWN, (uint8_t)(PDN_ASP | PDN_HP), (uint8_t)(PDN_ASP | PDN_HP));
  ok &= stepOk;
  Serial.println(stepOk ? F("pdn asp+hp set ok") : F("pdn asp+hp set fail"));
  printReg("POWER_DOWN", REG_POWER_DOWN);

  // Pop-free power-up sequence (datasheet 5.6.1 PCM)
  stepOk = writeReg(REG_POPFREE_1, 0x99);
  ok &= stepOk;
  Serial.println(stepOk ? F("popfree1 ok") : F("popfree1 fail"));
  stepOk = writeReg(REG_POPFREE_2, 0x20);
  ok &= stepOk;
  Serial.println(stepOk ? F("popfree2 ok") : F("popfree2 fail"));
  printReg("POPFREE_1", REG_POPFREE_1);
  printReg("POPFREE_2", REG_POPFREE_2);

  // Power up ASP interface and DAC/HP path
  stepOk = updateReg(REG_POWER_DOWN, 0x00, PDN_ASP); // data AND 0xBF
  ok &= stepOk;
  Serial.println(stepOk ? F("pdn asp clear ok") : F("pdn asp clear fail"));
  stepOk = updateReg(REG_POWER_DOWN, 0x00, PDN_HP);  // data AND 0xEF
  ok &= stepOk;
  Serial.println(stepOk ? F("pdn hp clear ok") : F("pdn hp clear fail"));
  printReg("POWER_DOWN", REG_POWER_DOWN);
  delay(12);

  // Restore pop-free registers to defaults
  stepOk = writeReg(REG_POPFREE_2, 0x00);
  ok &= stepOk;
  Serial.println(stepOk ? F("popfree2 clr ok") : F("popfree2 clr fail"));
  stepOk = writeReg(REG_POPFREE_1, 0x00);
  ok &= stepOk;
  Serial.println(stepOk ? F("popfree1 clr ok") : F("popfree1 clr fail"));

  Serial.println(ok ? F("init: success") : F("init: failed"));
  return ok;
}

static bool ensureDacInit() {
  if (dacInitialized) {
    return true;
  }
  for (uint8_t attempt = 0; attempt < INIT_RETRY_COUNT; attempt++) {
    if (initCs43198()) {
      dacInitialized = true;
      return true;
    }
    delay(INIT_RETRY_DELAY_MS);
  }
  return false;
}

// --- Serial console ---
static void printHelp() {
  Serial.println(F("Commands:"));
  Serial.println(F("  help"));
  Serial.println(F("  id"));
  Serial.println(F("  init"));
  Serial.println(F("  reset"));
  Serial.println(F("  test"));
  Serial.println(F("  r <addr_hex>"));
  Serial.println(F("  w <addr_hex> <value_hex>"));
  Serial.println(F("  m <addr_hex> <mask_hex> <value_hex>"));
  Serial.println(F("  int"));
}

static uint32_t parseHex(const char *s) {
  return (uint32_t)strtoul(s, nullptr, 16);
}

static void handleCommand(char *line) {
  char *cmd = strtok(line, " ");
  if (!cmd) {
    return;
  }
  if (strcmp(cmd, "help") == 0) {
    printHelp();
    return;
  }
  if (strcmp(cmd, "id") == 0) {
    uint8_t ab = 0;
    uint8_t cd = 0;
    uint8_t e = 0;
    if (readReg(REG_DEVICE_ID_AB, ab) &&
        readReg(REG_DEVICE_ID_CD, cd) &&
        readReg(REG_DEVICE_ID_E, e)) {
      Serial.print(F("DEVID_AB=0x"));
      Serial.print(ab, HEX);
      Serial.print(F(" DEVID_CD=0x"));
      Serial.print(cd, HEX);
      Serial.print(F(" DEVID_E=0x"));
      Serial.println(e, HEX);
    } else {
      Serial.println(F("I2C read failed"));
    }
    return;
  }
  if (strcmp(cmd, "init") == 0) {
    bool ok = initCs43198();
    dacInitialized = ok;
    Serial.println(ok ? F("init ok") : F("init failed"));
    return;
  }
  if (strcmp(cmd, "reset") == 0) {
    resetDac();
    dacInitialized = false;
    bool ok = ensureDacInit();
    Serial.println(ok ? F("reset+init ok") : F("reset+init failed"));
    return;
  }
  if (strcmp(cmd, "int") == 0) {
    uint8_t s1 = 0, s2 = 0;
    readReg(REG_INT_STATUS1, s1);
    readReg(REG_INT_STATUS2, s2);
    Serial.print(F("INT1=0x"));
    Serial.print(s1, HEX);
    Serial.print(F(" INT2=0x"));
    Serial.println(s2, HEX);
    return;
  }
  if (strcmp(cmd, "test") == 0) {
    // Verify write + readback using a mask register, then restore original value.
    uint8_t orig = 0;
    if (!readReg(REG_INT_MASK1, orig)) {
      Serial.println(F("I2C read failed"));
      return;
    }
    uint8_t toggled = orig ^ INT_MASK_XTAL_READY;
    if (!writeReg(REG_INT_MASK1, toggled)) {
      Serial.println(F("I2C write failed"));
      return;
    }
    uint8_t verify = 0;
    if (!readReg(REG_INT_MASK1, verify)) {
      Serial.println(F("I2C read failed"));
      return;
    }
    Serial.print(F("INT_MASK1 orig=0x"));
    Serial.print(orig, HEX);
    Serial.print(F(" write=0x"));
    Serial.print(toggled, HEX);
    Serial.print(F(" readback=0x"));
    Serial.println(verify, HEX);
    if (!writeReg(REG_INT_MASK1, orig)) {
      Serial.println(F("I2C restore failed"));
    }
    return;
  }
  if (strcmp(cmd, "r") == 0) {
    char *a = strtok(nullptr, " ");
    if (!a) {
      Serial.println(F("usage: r <addr_hex>"));
      return;
    }
    uint8_t val = 0;
    if (readReg(parseHex(a), val)) {
      Serial.print(F("0x"));
      Serial.println(val, HEX);
    } else {
      Serial.println(F("I2C read failed"));
    }
    return;
  }
  if (strcmp(cmd, "w") == 0) {
    char *a = strtok(nullptr, " ");
    char *v = strtok(nullptr, " ");
    if (!a || !v) {
      Serial.println(F("usage: w <addr_hex> <value_hex>"));
      return;
    }
    bool ok = writeReg(parseHex(a), (uint8_t)parseHex(v));
    Serial.println(ok ? F("ok") : F("fail"));
    return;
  }
  if (strcmp(cmd, "m") == 0) {
    char *a = strtok(nullptr, " ");
    char *m = strtok(nullptr, " ");
    char *v = strtok(nullptr, " ");
    if (!a || !m || !v) {
      Serial.println(F("usage: m <addr_hex> <mask_hex> <value_hex>"));
      return;
    }
    bool ok = updateReg(parseHex(a), (uint8_t)parseHex(v), (uint8_t)parseHex(m));
    Serial.println(ok ? F("ok") : F("fail"));
    return;
  }

  Serial.println(F("unknown cmd"));
}

void setup() {
  pinMode(PIN_CP2615_RESETN, OUTPUT);
  digitalWrite(PIN_CP2615_RESETN, HIGH);

  resetDac();
  Wire.begin();

  Serial.begin(115200);
  if (!ensureDacInit()) {
    Serial.println(F("auto-init failed"));
  }

  uint32_t serialStart = millis();
  while (!Serial && (millis() - serialStart < SERIAL_WAIT_MS)) {
    delay(10);
  }
  if (Serial) {
    printHelp();
  }
}

void loop() {
  static char line[64];
  static uint8_t idx = 0;

  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      line[idx] = '\0';
      if (idx > 0) {
        handleCommand(line);
        idx = 0;
      }
    } else if (idx < sizeof(line) - 1) {
      line[idx++] = c;
    }
  }
}
