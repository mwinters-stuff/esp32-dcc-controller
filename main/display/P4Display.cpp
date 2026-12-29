#include "P4Display.h"
#include "driver/i2c_master.h"
#include "driver/i2c_types.h"
#include "esp_err.h"
#include "esp_lcd_types.h"
#include "hal/gpio_types.h"
#include "hal/i2c_types.h"
#include "hal/lcd_types.h"
#include "hal/ledc_types.h"
#include "include/lvgl/core/lv_area.h"
#include "soc/clk_tree_defs.h"
#include "soc/gpio_num.h"

#include <cstdint>
#include <cstring>
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_cache.h>
#include <esp_check.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_ldo_regulator.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/projdefs.h>
#include <freertos/task.h>
#include <initializer_list>
#include <freertos/portmacro.h>

namespace {
constexpr char TAG[] = "P4Display";
constexpr gpio_num_t LCD_RESET = GPIO_NUM_5;
constexpr gpio_num_t BACKLIGHT = GPIO_NUM_23;
constexpr gpio_num_t TOUCH_RESET = GPIO_NUM_22;
constexpr gpio_num_t TOUCH_INT = GPIO_NUM_21;
constexpr gpio_num_t TOUCH_SDA = GPIO_NUM_7;
constexpr gpio_num_t TOUCH_SCL = GPIO_NUM_8;

struct InitCommand {
  uint8_t command;
  uint8_t size;
  uint8_t data[16];
};

// ST7701 initialization and video timings from the working JC4880P443C_I_W profile.
constexpr InitCommand panelCommands[] = {
    {0xff, 5, {0x77, 0x01, 0x00, 0x00, 0x13}},
    {0xef, 1, {0x08}},
    {0xff, 5, {0x77, 0x01, 0x00, 0x00, 0x10}},
    {0xc0, 2, {0x63, 0x00}},
    {0xc1, 2, {0x0d, 0x02}},
    {0xc2, 2, {0x10, 0x08}},
    {0xcc, 1, {0x10}},
    {0xb0, 16, {0x80, 0x09, 0x53, 0x0c, 0xd0, 0x07, 0x0c, 0x09, 0x09, 0x28, 0x06, 0xd4, 0x13, 0x69, 0x2b, 0x71}},
    {0xb1, 16, {0x80, 0x94, 0x5a, 0x10, 0xd3, 0x06, 0x0a, 0x08, 0x08, 0x25, 0x03, 0xd3, 0x12, 0x66, 0x6a, 0x0d}},
    {0xff, 5, {0x77, 0x01, 0x00, 0x00, 0x11}},
    {0xb0, 1, {0x5d}},
    {0xb1, 1, {0x58}},
    {0xb2, 1, {0x87}},
    {0xb3, 1, {0x80}},
    {0xb5, 1, {0x4e}},
    {0xb7, 1, {0x85}},
    {0xb8, 1, {0x21}},
    {0xb9, 2, {0x10, 0x1f}},
    {0xbb, 1, {0x03}},
    {0xbc, 1, {0x00}},
    {0xc1, 1, {0x78}},
    {0xc2, 1, {0x78}},
    {0xd0, 1, {0x88}},
    {0xe0, 3, {0x00, 0x3a, 0x02}},
    {0xe1, 11, {0x04, 0xa0, 0x00, 0xa0, 0x05, 0xa0, 0x00, 0xa0, 0x00, 0x40, 0x40}},
    {0xe2, 13, {0x30, 0x00, 0x40, 0x40, 0x32, 0xa0, 0x00, 0xa0, 0x00, 0xa0, 0x00, 0xa0, 0x00}},
    {0xe3, 4, {0x00, 0x00, 0x33, 0x33}},
    {0xe4, 2, {0x44, 0x44}},
    {0xe5, 16, {0x09, 0x2e, 0xa0, 0xa0, 0x0b, 0x30, 0xa0, 0xa0, 0x05, 0x2a, 0xa0, 0xa0, 0x07, 0x2c, 0xa0, 0xa0}},
    {0xe6, 4, {0x00, 0x00, 0x33, 0x33}},
    {0xe7, 2, {0x44, 0x44}},
    {0xe8, 16, {0x08, 0x2d, 0xa0, 0xa0, 0x0a, 0x2f, 0xa0, 0xa0, 0x04, 0x29, 0xa0, 0xa0, 0x06, 0x2b, 0xa0, 0xa0}},
    {0xeb, 7, {0x00, 0x00, 0x4e, 0x4e, 0x00, 0x00, 0x00}},
    {0xec, 2, {0x08, 0x01}},
    {0xed, 16, {0xb0, 0x2b, 0x98, 0xa4, 0x56, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xf7, 0x65, 0x4a, 0x89, 0xb2, 0x0b}},
    {0xef, 6, {0x08, 0x08, 0x08, 0x45, 0x3f, 0x54}},
    {0xff, 5, {0x77, 0x01, 0x00, 0x00, 0x00}},
};

void delayMs(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms + portTICK_PERIOD_MS - 1)); }

esp_err_t readTouchRegister(i2c_master_dev_handle_t touch, uint16_t reg, uint8_t *data, size_t size) {
  const uint8_t address[] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg)};
  return i2c_master_transmit_receive(touch, address, sizeof(address), data, size, 20);
}
} // namespace

esp_err_t P4Display::begin() {
  esp_ldo_channel_config_t ldo = {};
  ldo.chan_id = 3;
  ldo.voltage_mv = 2500;
  esp_ldo_channel_handle_t ldoHandle = nullptr;
  ESP_RETURN_ON_ERROR(esp_ldo_acquire_channel(&ldo, &ldoHandle), TAG, "MIPI LDO");

  esp_lcd_dsi_bus_config_t bus = {};
  bus.bus_id = 0;
  bus.num_data_lanes = 2;
  bus.phy_clk_src = MIPI_DSI_PHY_PLLREF_CLK_SRC_DEFAULT;
  bus.lane_bit_rate_mbps = 500;
  esp_lcd_dsi_bus_handle_t dsi = nullptr;
  ESP_RETURN_ON_ERROR(esp_lcd_new_dsi_bus(&bus, &dsi), TAG, "MIPI bus");

  esp_lcd_dbi_io_config_t dbi = {};
  dbi.lcd_cmd_bits = 8;
  dbi.lcd_param_bits = 8;
  esp_lcd_panel_io_handle_t io = nullptr;
  ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_dbi(dsi, &dbi, &io), TAG, "panel IO");

  esp_lcd_dpi_panel_config_t dpi = {};
  dpi.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT;
  dpi.dpi_clock_freq_mhz = 34;
  dpi.in_color_format = LCD_COLOR_FMT_RGB565;
  dpi.out_color_format = LCD_COLOR_FMT_RGB565;
  dpi.num_fbs = 1;
  dpi.video_timing.h_size = screenWidth;
  dpi.video_timing.v_size = screenHeight;
  dpi.video_timing.hsync_pulse_width = 12;
  dpi.video_timing.hsync_back_porch = 42;
  dpi.video_timing.hsync_front_porch = 42;
  dpi.video_timing.vsync_pulse_width = 2;
  dpi.video_timing.vsync_back_porch = 8;
  dpi.video_timing.vsync_front_porch = 166;
  esp_lcd_panel_handle_t panel = nullptr;
  ESP_RETURN_ON_ERROR(esp_lcd_new_panel_dpi(dsi, &dpi, &panel), TAG, "DPI panel");

  ESP_RETURN_ON_ERROR(gpio_set_direction(LCD_RESET, GPIO_MODE_OUTPUT), TAG, "LCD reset GPIO");
  ESP_RETURN_ON_ERROR(gpio_set_level(LCD_RESET, 0), TAG, "LCD reset low");
  delayMs(20);
  ESP_RETURN_ON_ERROR(gpio_set_level(LCD_RESET, 1), TAG, "LCD reset high");
  delayMs(120);
  for (const auto &command : panelCommands) {
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, command.command, command.data, command.size), TAG, "panel init");
  }
  ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x11, nullptr, 0), TAG, "panel sleep out");
  delayMs(120);
  ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x29, nullptr, 0), TAG, "panel display on");
  delayMs(20);
  ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "panel start");
  void *fb = nullptr;
  ESP_RETURN_ON_ERROR(esp_lcd_dpi_panel_get_frame_buffer(panel, 1, &fb), TAG, "panel framebuffer");
  ESP_RETURN_ON_FALSE(fb != nullptr, ESP_ERR_NO_MEM, TAG, "panel framebuffer missing");
  framebuffer_ = static_cast<uint16_t *>(fb);
  memset(framebuffer_, 0, screenWidth * screenHeight * sizeof(uint16_t));
  ESP_RETURN_ON_ERROR(esp_cache_msync(framebuffer_, screenWidth * screenHeight * sizeof(uint16_t),
                                      ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED),
                      TAG, "framebuffer sync");

  ledc_timer_config_t timer = {};
  timer.speed_mode = LEDC_LOW_SPEED_MODE;
  timer.duty_resolution = LEDC_TIMER_8_BIT;
  timer.timer_num = LEDC_TIMER_0;
  timer.freq_hz = 5000;
  timer.clk_cfg = LEDC_AUTO_CLK;
  ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "backlight timer");
  ledc_channel_config_t channel = {};
  channel.gpio_num = BACKLIGHT;
  channel.speed_mode = LEDC_LOW_SPEED_MODE;
  channel.channel = LEDC_CHANNEL_0;
  channel.timer_sel = LEDC_TIMER_0;
  ESP_RETURN_ON_ERROR(ledc_channel_config(&channel), TAG, "backlight channel");

  i2c_master_bus_config_t i2c = {};
  i2c.i2c_port = I2C_NUM_0;
  i2c.sda_io_num = TOUCH_SDA;
  i2c.scl_io_num = TOUCH_SCL;
  i2c.clk_source = I2C_CLK_SRC_DEFAULT;
  i2c.glitch_ignore_cnt = 7;
  i2c.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t touchBus = nullptr;
  ESP_RETURN_ON_ERROR(i2c_new_master_bus(&i2c, &touchBus), TAG, "touch I2C");

  uint8_t address = 0;
  for (uint8_t candidate : {uint8_t{0x5d}, uint8_t{0x14}}) {
    if (i2c_master_probe(touchBus, candidate, 20) == ESP_OK) {
      address = candidate;
      break;
    }
  }
  if (!address) {
    ESP_RETURN_ON_ERROR(gpio_set_direction(TOUCH_INT, GPIO_MODE_OUTPUT), TAG, "touch INT GPIO");
    ESP_RETURN_ON_ERROR(gpio_set_level(TOUCH_INT, 0), TAG, "touch address");
    ESP_RETURN_ON_ERROR(gpio_set_direction(TOUCH_RESET, GPIO_MODE_OUTPUT), TAG, "touch reset GPIO");
    ESP_RETURN_ON_ERROR(gpio_set_level(TOUCH_RESET, 0), TAG, "touch reset low");
    delayMs(10);
    ESP_RETURN_ON_ERROR(gpio_set_level(TOUCH_RESET, 1), TAG, "touch reset high");
    delayMs(8);
    ESP_RETURN_ON_ERROR(gpio_set_direction(TOUCH_INT, GPIO_MODE_INPUT), TAG, "touch INT input");
    delayMs(50);
    ESP_RETURN_ON_ERROR(i2c_master_probe(touchBus, 0x5d, 20), TAG, "GT911 not detected");
    address = 0x5d;
  }
  i2c_device_config_t dev = {};
  dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  dev.device_address = address;
  dev.scl_speed_hz = 100000;
  ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(touchBus, &dev, &touch_), TAG, "GT911 device");
  ESP_LOGI(TAG, "GT911 at 0x%02x", address);
  return ESP_OK;
}

void P4Display::setBrightness(uint8_t brightness) {
  ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, brightness));
  ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

bool P4Display::getTouch(int32_t *x, int32_t *y) {
  uint8_t status = 0;
  esp_err_t err = readTouchRegister(touch_, 0x814e, &status, 1);
  if (err == ESP_OK && (status & 0x80)) {
    if (status & 0x0f) {
      uint8_t point[7];
      err = readTouchRegister(touch_, 0x814f, point, sizeof(point));
      if (err == ESP_OK) {
        lastX_ = point[1] | (point[2] << 8);
        lastY_ = point[3] | (point[4] << 8);
        touching_ = lastX_ < screenWidth && lastY_ < screenHeight;
      }
    } else {
      touching_ = false;
    }
    const uint8_t clear[] = {0x81, 0x4e, 0};
    esp_err_t clearErr = i2c_master_transmit(touch_, clear, sizeof(clear), 20);
    if (err == ESP_OK) {
      err = clearErr;
    }
  }
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "GT911 read failed: %s", esp_err_to_name(err));
    touching_ = false;
  }
  *x = lastX_;
  *y = lastY_;
  return touching_;
}

void P4Display::flush(const lv_area_t *area, const uint8_t *pixels) {
  const size_t width = area->x2 - area->x1 + 1;
  const size_t height = area->y2 - area->y1 + 1;
  for (size_t row = 0; row < height; ++row) {
    memcpy(framebuffer_ + (area->y1 + row) * screenWidth + area->x1, pixels + row * width * sizeof(uint16_t),
           width * sizeof(uint16_t));
  }
  ESP_ERROR_CHECK(esp_cache_msync(framebuffer_ + area->y1 * screenWidth, height * screenWidth * sizeof(uint16_t),
                                  ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED));
}
