#include "leafre_clock.h"
#include "esphome/core/log.h"

namespace esphome {
namespace leafre_clock {

static const char *const TAG = "leafre_clock";

const uint8_t LeafreClock::DIGIT_ADDR[4] = {0x0E, 0x0D, 0x0B, 0x07};
const uint8_t LeafreClock::SEG_TABLE[10] = {
    0x3F, 0x30, 0x5B, 0x79, 0x74,
    0x6D, 0x6F, 0x38, 0x7F, 0x7D,
};

// ── Display logic ─────────────────────────────────────────────────────────────

void LeafreClock::set_display_(int hour, int minute) {
  bool pm = hour >= 12;
  int h12 = hour % 12;
  if (h12 == 0) h12 = 12;

  frame_data_[0] = (pm ? 0x80 : 0x00) | SEG_TABLE[h12 / 10];
  frame_data_[1] = 0x80 | SEG_TABLE[h12 % 10];
  frame_data_[2] = 0x80 | SEG_TABLE[minute / 10];
  frame_data_[3] = SEG_TABLE[minute % 10];

  for (int d = 0; d < 4; d++) {
    digit_nsym_[d] = build_data_frame(digit_frames_[d], DIGIT_ADDR[d], frame_data_[d]);
  }
}

// ── RMT callback (ISR context) ────────────────────────────────────────────────
// Only selects next frame and notifies the tx task. Must not call rmt_transmit.

bool IRAM_ATTR LeafreClock::on_frame_done_(rmt_channel_handle_t channel,
                                            const rmt_tx_done_event_data_t *edata,
                                            void *user_ctx) {
  auto *self = static_cast<LeafreClock *>(user_ctx);

  if (self->blank_count_ > 0) {
    self->next_data_ = self->blank_frame_;
    self->next_nsym_ = self->blank_nsym_;
    self->blank_count_--;
  } else {
    int d = self->cur_digit_;
    self->next_data_ = self->digit_frames_[d];
    self->next_nsym_ = self->digit_nsym_[d];
    self->cur_digit_ = (d + 1) % 4;
    self->blank_count_ = self->blank_frames_;
  }

  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(self->tx_task_handle_, &woken);
  portYIELD_FROM_ISR(woken);
  return false;
}

// ── TX task ───────────────────────────────────────────────────────────────────
// Calls rmt_transmit from task context (safe for mutex / queue operations).

void LeafreClock::tx_task_(void *arg) {
  auto *self = static_cast<LeafreClock *>(arg);
  rmt_transmit_config_t tx_cfg = {
      .loop_count = 0,
      .flags = {0},
  };
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    rmt_sync_reset(self->sync_manager_);
    rmt_transmit(self->clock_channel_, self->clock_encoder_, clock_pattern,
                 sizeof(clock_pattern), &tx_cfg);
    rmt_transmit(self->data_channel_, self->data_encoder_, self->next_data_,
                 self->next_nsym_ * sizeof(rmt_symbol_word_t), &tx_cfg);
  }
}

// ── Component lifecycle ───────────────────────────────────────────────────────

void LeafreClock::setup() {
  esp_err_t err;

  ESP_LOGI(TAG, "setup: clock TX channel GPIO %d", (int)clock_pin_);
  rmt_tx_channel_config_t clock_cfg = {
      .gpio_num          = clock_pin_,
      .clk_src           = RMT_CLK_SRC_DEFAULT,
      .resolution_hz     = RMT_RESOLUTION_HZ,
      .mem_block_symbols = 48,
      .trans_queue_depth = 2,
  };
  err = rmt_new_tx_channel(&clock_cfg, &clock_channel_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_new_tx_channel (clock) failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: data TX channel GPIO %d", (int)data_pin_);
  rmt_tx_channel_config_t data_cfg = {
      .gpio_num          = data_pin_,
      .clk_src           = RMT_CLK_SRC_DEFAULT,
      .resolution_hz     = RMT_RESOLUTION_HZ,
      .mem_block_symbols = 48,
      .trans_queue_depth = 2,
  };
  err = rmt_new_tx_channel(&data_cfg, &data_channel_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_new_tx_channel (data) failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: encoders");
  rmt_copy_encoder_config_t enc_cfg = {};
  err = rmt_new_copy_encoder(&enc_cfg, &clock_encoder_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_new_copy_encoder (clock) failed: %d", err); return; }
  err = rmt_new_copy_encoder(&enc_cfg, &data_encoder_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_new_copy_encoder (data) failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: registering callback");
  rmt_tx_event_callbacks_t cbs = {
      .on_trans_done = on_frame_done_,
  };
  err = rmt_tx_register_event_callbacks(clock_channel_, &cbs, this);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_tx_register_event_callbacks failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: enabling channels");
  err = rmt_enable(clock_channel_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_enable (clock) failed: %d", err); return; }
  err = rmt_enable(data_channel_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_enable (data) failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: sync manager");
  rmt_channel_handle_t tx_channels[] = {clock_channel_, data_channel_};
  rmt_sync_manager_config_t sync_cfg = {
      .tx_channel_array = tx_channels,
      .array_size       = 2,
  };
  err = rmt_new_sync_manager(&sync_cfg, &sync_manager_);
  if (err != ESP_OK) { ESP_LOGE(TAG, "rmt_new_sync_manager failed: %d", err); return; }

  ESP_LOGI(TAG, "setup: building frames");
  set_display_(12, 0);
  blank_nsym_ = build_data_frame(blank_frame_, 0x0F, 0x00);

  ESP_LOGI(TAG, "setup: creating tx task");
  xTaskCreate(tx_task_, "rmt_tx", 4096, this, configMAX_PRIORITIES - 1, &tx_task_handle_);

  ESP_LOGI(TAG, "setup: first transmit (digit_nsym[0]=%d)", digit_nsym_[0]);
  rmt_transmit_config_t tx_cfg = {
      .loop_count = 0,
      .flags = {0},
  };
  rmt_transmit(clock_channel_, clock_encoder_, clock_pattern,
               sizeof(clock_pattern), &tx_cfg);
  rmt_transmit(data_channel_, data_encoder_, digit_frames_[0],
               digit_nsym_[0] * sizeof(rmt_symbol_word_t), &tx_cfg);

  ESP_LOGI(TAG, "setup: complete");
}

void LeafreClock::loop() {
  auto now = time_->now();
  if (!now.is_valid()) return;
  if (now.hour == last_hour_ && now.minute == last_minute_) return;
  last_hour_ = now.hour;
  last_minute_ = now.minute;
  set_display_(now.hour, now.minute);
}

void LeafreClock::dump_config() {
  ESP_LOGCONFIG(TAG, "Leafre Clock:");
  ESP_LOGCONFIG(TAG, "  CLK pin: %d", (int)clock_pin_);
  ESP_LOGCONFIG(TAG, "  DAT pin: %d", (int)data_pin_);
  ESP_LOGCONFIG(TAG, "  Blank frames: %d", blank_frames_);
}

}  // namespace leafre_clock
}  // namespace esphome
