#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"

namespace esphome {
namespace rmt_sync_tx {

// Max RMT symbols per channel. Each symbol covers 2 transitions.
// CLK: 36 transitions/frame × 4 frames = 144 → 72 symbols
// DAT: ~16 transitions/frame × 4 frames = 64  → 32 symbols
// 128 gives comfortable headroom and uses 2 RMT memory blocks per channel.
static const size_t MAX_SYMBOLS = 128;

class RmtSyncTx : public Component {
 public:
  void set_clock_pin(int pin) { clock_pin_ = pin; }
  void set_data_pin(int pin) { data_pin_ = pin; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }

  // Update the displayed time. Triggers a buffer rebuild + TX restart on next loop().
  void set_time(uint8_t hour24, uint8_t minute);

  

 protected:
  int clock_pin_{-1};
  int data_pin_{-1};

  rmt_channel_handle_t chans_[2];

  rmt_channel_handle_t clk_chan_{nullptr};
  rmt_channel_handle_t dat_chan_{nullptr};
  rmt_sync_manager_handle_t sync_mgr_{nullptr};
  rmt_encoder_handle_t clk_enc_{nullptr};
  rmt_encoder_handle_t dat_enc_{nullptr};

  rmt_symbol_word_t clk_syms_[MAX_SYMBOLS];
  rmt_symbol_word_t dat_syms_[MAX_SYMBOLS];
  size_t clk_sym_count_{0};
  size_t dat_sym_count_{0};

  uint8_t hour24_{0};
  uint8_t minute_{0};
  bool pending_update_{false};
  bool running_{false};

  void build_symbols_();
  void start_tx_();
  void stop_tx_();

  static uint8_t digit_seg_(char c);
  static uint8_t pos_addr_(uint8_t pos);
};

}  // namespace rmt_sync_tx
}  // namespace esphome
