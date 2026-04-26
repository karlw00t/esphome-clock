#pragma once

#include "esphome/core/component.h"
#include "esphome/components/time/real_time_clock.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rmt_timings.h"

namespace esphome {
namespace leafre_clock {

class LeafreClock : public Component {
 public:
  void set_clock_pin(int pin) { clock_pin_ = (gpio_num_t)pin; }
  void set_data_pin(int pin) { data_pin_ = (gpio_num_t)pin; }
  void set_blank_frames(int count) { blank_frames_ = count; }
  void set_time_source(time::RealTimeClock *time) { time_ = time; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }

 protected:
  gpio_num_t clock_pin_{GPIO_NUM_6};
  gpio_num_t data_pin_{GPIO_NUM_7};
  time::RealTimeClock *time_{nullptr};

  int last_hour_{-1};
  int last_minute_{-1};

  rmt_channel_handle_t clock_channel_{nullptr};
  rmt_channel_handle_t data_channel_{nullptr};
  rmt_encoder_handle_t clock_encoder_{nullptr};
  rmt_encoder_handle_t data_encoder_{nullptr};
  rmt_sync_manager_handle_t sync_manager_{nullptr};

  volatile uint8_t frame_data_[4]{0, 0, 0, 0};
  int digit_nsym_[4]{0, 0, 0, 0};
  rmt_symbol_word_t digit_frames_[4][16]{};
  volatile int cur_digit_{0};

  rmt_symbol_word_t blank_frame_[16]{};
  int blank_nsym_{0};
  int blank_frames_{5};
  int blank_count_{0};

  // Next frame to transmit — written by ISR, read by tx_task_
  rmt_symbol_word_t *next_data_{nullptr};
  int next_nsym_{0};
  TaskHandle_t tx_task_handle_{nullptr};

  static const uint8_t DIGIT_ADDR[4];
  static const uint8_t SEG_TABLE[10];

  void set_display_(int hour, int minute);
  static void tx_task_(void *arg);

  static bool IRAM_ATTR on_frame_done_(rmt_channel_handle_t channel,
                                       const rmt_tx_done_event_data_t *edata,
                                       void *user_ctx);
};

}  // namespace leafre_clock
}  // namespace esphome
