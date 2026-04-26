#include "rmt_sync_tx.h"
#include "esphome/core/log.h"
#include <cstdio>
#include <vector>

namespace esphome {
namespace rmt_sync_tx {

static const char *const TAG = "rmt_sync_tx";

// ---------------------------------------------------------------------------
// Protocol helpers
// ---------------------------------------------------------------------------

uint8_t RmtSyncTx::pos_addr_(uint8_t pos) {
  switch (pos) {
    case 1: return 0b1110;
    case 2: return 0b1101;
    case 3: return 0b1011;
    case 4: return 0b0111;
    default: return 0b1101;
  }
}

uint8_t RmtSyncTx::digit_seg_(char c) {
  switch (c) {
    case '0': return 0b0111111;
    case '1': return 0b0110000;
    case '2': return 0b1011011;
    case '3': return 0b1110100;
    case '4': return 0b1111001;
    case '5': return 0b1101101;
    case '6': return 0b1101111;
    case '7': return 0b0111000;
    case '8': return 0b1111111;
    case '9': return 0b1111101;
    default:  return 0b0000000;
  }
}

// ---------------------------------------------------------------------------
// Symbol builder
// ---------------------------------------------------------------------------

void RmtSyncTx::build_symbols_() {
  // struct Trans { uint16_t dur; uint8_t lvl; };
  // std::vector<Trans> clk_t, dat_t;
  // clk_t.reserve(160);
  // dat_t.reserve(80);

  // // Initial pin state: CLK=LOW, DAT=HIGH (the state the protocol ends each
  // // full cycle in, so this is consistent at the loop wrap-around too).
  // uint8_t clk = 0, dat = 1;
  // uint32_t clk_acc = 0, dat_acc = 0;

  // auto flush_clk = [&](uint8_t new_lvl) {
    // if (new_lvl != clk) {
      // if (clk_acc > 0) clk_t.push_back({(uint16_t)clk_acc, clk});
      // clk = new_lvl;
      // clk_acc = 0;
    // }
  // };
  // auto flush_dat = [&](uint8_t new_lvl) {
    // if (new_lvl != dat) {
      // if (dat_acc > 0) dat_t.push_back({(uint16_t)dat_acc, dat});
      // dat = new_lvl;
      // dat_acc = 0;
    // }
  // };
  // auto tick = [&](uint32_t us) { clk_acc += us; dat_acc += us; };

  // auto send_bit = [&](bool bit) {
    // flush_dat(bit ? 1 : 0); tick(5);
    // flush_clk(1);            tick(5);
    // flush_clk(0);            tick(5);
  // };

  // auto send_frame = [&](uint8_t data, uint8_t pos) {
    // uint8_t addr = pos_addr_(pos);
    // flush_clk(0); flush_dat(1); tick(5);
    // // 4 address bits (MSB first)
    // for (int i = 3; i >= 0; i--) send_bit((addr >> i) & 1);
    // // 5 reserved zero bits
    // for (int i = 0; i < 5; i++) send_bit(0);
    // // Bit-9 boundary marker: extended CLK HIGH
    // flush_dat(0); tick(5);
    // flush_clk(1); tick(10);
    // flush_clk(0); tick(5);
    // // Data bits 7..1
    // for (int i = 7; i >= 1; i--) send_bit((data >> i) & 1);
    // // Last data bit (bit 0) + end-of-frame latch strobe
    // flush_dat((data & 1) ? 1 : 0); tick(5);
    // flush_clk(1); tick(2);
    // flush_dat(0); tick(1);
    // flush_dat(1); tick(1);
    // flush_clk(0); tick(5);
    // // End state: CLK=0, DAT=1 — matches initial state for seamless looping
  // };

  // // Compute display bytes from stored time
  // int h = (int)hour24_ % 12;
  // if (h == 0) h = 12;
  // bool pm = hour24_ >= 12;
  // char digits[5];
  // snprintf(digits, sizeof(digits), "%02d%02d", h, (int)minute_);

  // uint8_t seg[4] = {
    // (uint8_t)((pm ? 0x80 : 0x00) | digit_seg_(digits[0])),
    // (uint8_t)(0x80 | digit_seg_(digits[1])),   // colon top always on
    // (uint8_t)(0x80 | digit_seg_(digits[2])),   // colon bottom always on
    // (uint8_t)(digit_seg_(digits[3])),
  // };

  // for (int pos = 1; pos <= 4; pos++) {
    // send_frame(seg[pos - 1], pos);
  // }

  // // Flush any remaining accumulated time on both pins
  // if (clk_acc > 0) clk_t.push_back({(uint16_t)clk_acc, clk});
  // if (dat_acc > 0) dat_t.push_back({(uint16_t)dat_acc, dat});

  // // Pack transition lists into rmt_symbol_word_t pairs
  // auto pack = [](const std::vector<Trans> &t, rmt_symbol_word_t *syms, size_t max, size_t &count) {
    // count = 0;
    // for (size_t i = 0; i < t.size() && count < max; i += 2) {
      // rmt_symbol_word_t sym{};
      // sym.level0 = t[i].lvl;
      // sym.duration0 = t[i].dur;
      // if (i + 1 < t.size()) {
        // sym.level1 = t[i + 1].lvl;
        // sym.duration1 = t[i + 1].dur;
      // } else {
        // // Odd transition: pad with a 0-duration placeholder (harmless)
        // sym.level1 = t[i].lvl;
        // sym.duration1 = 0;
      // }
      // syms[count++] = sym;
    // }
  // };

  // pack(clk_t, clk_syms_, MAX_SYMBOLS, clk_sym_count_);
  // pack(dat_t, dat_syms_, MAX_SYMBOLS, dat_sym_count_);

  // ESP_LOGD(TAG, "Symbols built: CLK=%d DAT=%d (transitions: CLK=%d DAT=%d)",
           // (int)clk_sym_count_, (int)dat_sym_count_, (int)clk_t.size(), (int)dat_t.size());
}

// ---------------------------------------------------------------------------
// RMT transmit helpers
// ---------------------------------------------------------------------------

void RmtSyncTx::start_tx_() {
  // rmt_transmit_config_t tx_cfg{};
  // tx_cfg.loop_count = -1;  // infinite hardware loop

  // ESP_ERROR_CHECK(rmt_sync_reset(sync_mgr_));
  // ESP_ERROR_CHECK(rmt_transmit(clk_chan_, clk_enc_,
                               // clk_syms_,
                               // clk_sym_count_ * sizeof(rmt_symbol_word_t),
                               // &tx_cfg));
  // ESP_ERROR_CHECK(rmt_transmit(dat_chan_, dat_enc_,
                               // dat_syms_,
                               // dat_sym_count_ * sizeof(rmt_symbol_word_t),
                               // &tx_cfg));
  // running_ = true;
// }

// void RmtSyncTx::stop_tx_() {
  // if (!running_) return;
  // ESP_ERROR_CHECK(rmt_disable(clk_chan_));
  // ESP_ERROR_CHECK(rmt_disable(dat_chan_));
  // ESP_ERROR_CHECK(rmt_enable(clk_chan_));
  // ESP_ERROR_CHECK(rmt_enable(dat_chan_));
  // running_ = false;
}

// ---------------------------------------------------------------------------
// Component lifecycle
// ---------------------------------------------------------------------------

void RmtSyncTx::setup() {
  ESP_LOGI(TAG, "RMT Sync TX:1");
  // CLK channel 
  rmt_tx_channel_config_t clk_cfg{};
  clk_cfg.gpio_num = (gpio_num_t)clock_pin_;
  clk_cfg.clk_src = RMT_CLK_SRC_DEFAULT;
  clk_cfg.resolution_hz = 1000000;  // 1 tick = 1 µs
  clk_cfg.mem_block_symbols = 128;  // 2 memory blocks
  clk_cfg.trans_queue_depth = 4;
  ESP_ERROR_CHECK(rmt_new_tx_channel(&clk_cfg, &clk_chan_));

  // DAT channel
  rmt_tx_channel_config_t dat_cfg{};
  dat_cfg.gpio_num = (gpio_num_t)data_pin_;
  dat_cfg.clk_src = RMT_CLK_SRC_DEFAULT;
  dat_cfg.resolution_hz = 1000000;
  dat_cfg.mem_block_symbols = 128;
  dat_cfg.trans_queue_depth = 4;
  ESP_ERROR_CHECK(rmt_new_tx_channel(&dat_cfg, &dat_chan_));

  // Sync manager — both channels start simultaneously
  this->chans_[0] = clk_chan_;
  this->chans_[1] = dat_chan_;

  rmt_sync_manager_config_t sync_cfg = {};
  sync_cfg.tx_channel_array = this->chans_; // Use the member variable
  sync_cfg.array_size = 2;
  
  // This is the line that was failing (BT4)
  ESP_ERROR_CHECK(rmt_new_sync_manager(&sync_cfg, &sync_mgr_));

  // // Copy encoders (one per channel)
  // rmt_copy_encoder_config_t enc_cfg{};
  // ESP_ERROR_CHECK(rmt_new_copy_encoder(&enc_cfg, &clk_enc_));
  // ESP_ERROR_CHECK(rmt_new_copy_encoder(&enc_cfg, &dat_enc_));

  // ESP_ERROR_CHECK(rmt_enable(clk_chan_));
  // ESP_ERROR_CHECK(rmt_enable(dat_chan_));

  // // Build initial symbols (defaults to 12:00 AM until set_time is called)
  // build_symbols_();
  // start_tx_();
}

void RmtSyncTx::loop() {
  // if (pending_update_) {
    // pending_update_ = false;
    // stop_tx_();
    // build_symbols_();
    // start_tx_();
  // }
}

void RmtSyncTx::set_time(uint8_t hour24, uint8_t minute) {
  hour24_ = hour24;
  minute_ = minute;
  pending_update_ = true;
}

void RmtSyncTx::dump_config() {
  ESP_LOGCONFIG(TAG, "RMT Sync TX:");
  ESP_LOGCONFIG(TAG, "  CLK pin: %d", clock_pin_);
  ESP_LOGCONFIG(TAG, "  DAT pin: %d", data_pin_);
}

}  // namespace rmt_sync_tx
}  // namespace esphome
