// rc522_nfc.h — v1.00 — 2026-11-30
// Driver MFRC522/RC522 (SPI) per OpenSpool: legge tag Bambu Lab e tag NTAG con NDEF.
// Basato sul funzionamento del chip (datasheet NXP MFRC522) e sul comportamento della
// libreria Arduino MFRC522; scritto da zero per usare nfc::NfcTag del progetto.
#pragma once

#include <memory>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/components/spi/spi.h"
#include "esphome/components/nfc/nfc.h"
#include "esphome/components/nfc/nfc_tag.h"
#include "esphome/components/nfc/automation.h"

namespace esphome {
namespace rc522_nfc {

class RC522Nfc : public PollingComponent,
                 public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW, spi::CLOCK_PHASE_LEADING,
                                       spi::DATA_RATE_1MHZ> {
 public:
  void setup() override;
  void dump_config() override;
  void update() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_reset_pin(GPIOPin *pin) { this->reset_pin_ = pin; }
  void register_ontag_trigger(nfc::NfcOnTagTrigger *t) { this->triggers_ontag_.push_back(t); }
  void register_ontagremoved_trigger(nfc::NfcOnTagTrigger *t) { this->triggers_ontagremoved_.push_back(t); }

 protected:
  // --- registri MFRC522 (indirizzo << 1) ---
  static const uint8_t COMMAND_REG = 0x01 << 1;
  static const uint8_t COM_IRQ_REG = 0x04 << 1;
  static const uint8_t DIV_IRQ_REG = 0x05 << 1;
  static const uint8_t ERROR_REG = 0x06 << 1;
  static const uint8_t STATUS2_REG = 0x08 << 1;
  static const uint8_t FIFO_DATA_REG = 0x09 << 1;
  static const uint8_t FIFO_LEVEL_REG = 0x0A << 1;
  static const uint8_t CONTROL_REG = 0x0C << 1;
  static const uint8_t BIT_FRAMING_REG = 0x0D << 1;
  static const uint8_t COLL_REG = 0x0E << 1;
  static const uint8_t MODE_REG = 0x11 << 1;
  static const uint8_t TX_CONTROL_REG = 0x14 << 1;
  static const uint8_t TX_ASK_REG = 0x15 << 1;
  static const uint8_t RF_CFG_REG = 0x26 << 1;
  static const uint8_t T_MODE_REG = 0x2A << 1;
  static const uint8_t T_PRESCALER_REG = 0x2B << 1;
  static const uint8_t T_RELOAD_REG_H = 0x2C << 1;
  static const uint8_t T_RELOAD_REG_L = 0x2D << 1;
  static const uint8_t CRC_RESULT_REG_H = 0x21 << 1;
  static const uint8_t CRC_RESULT_REG_L = 0x22 << 1;
  static const uint8_t VERSION_REG = 0x37 << 1;

  // --- comandi del chip ---
  static const uint8_t CMD_IDLE = 0x00;
  static const uint8_t CMD_CALC_CRC = 0x03;
  static const uint8_t CMD_TRANSCEIVE = 0x0C;
  static const uint8_t CMD_MF_AUTHENT = 0x0E;
  static const uint8_t CMD_SOFT_RESET = 0x0F;

  uint8_t read_reg_(uint8_t reg);
  void write_reg_(uint8_t reg, uint8_t value);
  void set_bits_(uint8_t reg, uint8_t mask);
  void clear_bits_(uint8_t reg, uint8_t mask);

  bool chip_init_();
  bool calc_crc_(const uint8_t *data, uint8_t len, uint8_t out[2]);
  // Trasmette `tx`, riceve in `rx`. `tx_last_bits` = bit validi dell'ultimo byte (0 = tutti, 7 per REQA).
  bool transceive_(const std::vector<uint8_t> &tx, std::vector<uint8_t> &rx, uint8_t tx_last_bits = 0,
                   uint8_t command = CMD_TRANSCEIVE, uint8_t wait_irq = 0x30);
  bool request_(bool wake_halted, uint8_t atqa[2]);
  bool select_(std::vector<uint8_t> &uid, uint8_t &sak);
  void halt_();
  void stop_crypto_();

  bool auth_block_(uint8_t block, const uint8_t key[6], const std::vector<uint8_t> &uid);
  bool read_block_(uint8_t block, uint8_t out[16]);

  std::unique_ptr<nfc::NfcTag> read_bambu_tag_(std::vector<uint8_t> &uid);
  std::unique_ptr<nfc::NfcTag> read_ntag_(std::vector<uint8_t> &uid);
  std::unique_ptr<nfc::NfcTag> read_tag_(std::vector<uint8_t> &uid, uint8_t sak);

  GPIOPin *reset_pin_{nullptr};
  bool chip_ok_{false};
  std::vector<uint8_t> current_uid_;
  uint8_t misses_{0};
  std::vector<nfc::NfcOnTagTrigger *> triggers_ontag_;
  std::vector<nfc::NfcOnTagTrigger *> triggers_ontagremoved_;
};

}  // namespace rc522_nfc
}  // namespace esphome
