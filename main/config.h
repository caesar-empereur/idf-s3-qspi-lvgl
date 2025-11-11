#include <stdio.h>
#include <unistd.h>
#include <sys/lock.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "lv_demos.h"
#include "esp_lcd_qspi_amoled.h"

static const char *TAG = "example";

#define LCD_HOST    SPI2_HOST
#define TOUCH_HOST  I2C_NUM_0

#if LV_COLOR_DEPTH == 16
#define LCD_BIT_PER_PIXEL       (16)
#define LV_COLOR_FORMAT  LV_COLOR_FORMAT_RGB565
#define LCD_RGB_ELEMENT_ORDER LCD_RGB_ELEMENT_ORDER_RGB
#elif LV_COLOR_DEPTH == 24
#define LCD_BIT_PER_PIXEL       (24)
#define LV_COLOR_FORMAT  LV_COLOR_FORMAT_RGB888
#define LCD_RGB_ELEMENT_ORDER LCD_RGB_ELEMENT_ORDER_BGR
#endif

#define EXAMPLE_USE_TOUCH               1 //开启或者关闭触摸

static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_panel_io_handle_t io_handle = NULL;

#define CST816_ID   1
#define CST820_ID   2
#define CHSC6417_ID 3

#define EXAMPLE_LVGL_TICK_PERIOD_MS    2
#define EXAMPLE_LVGL_TASK_MAX_DELAY_MS 500
#define EXAMPLE_LVGL_TASK_MIN_DELAY_MS 1
#define EXAMPLE_LVGL_TASK_STACK_SIZE   (4 * 1024 * 2)
#define EXAMPLE_LVGL_TASK_PRIORITY     2

#define AM196Q410502LK_196_410x502   1
#define AM178Q368448LK_178_368x448   2
#define AM151Q466466LK_151_466x466_C 3
#define AM160Q480480LK_160_480x480_C 4
#define AM201Q240296LK_201_240x296   5
#define AM200Q460460LK_200_460x460   6
#define AM160Q320360ZS_160_320x360   7
#define AM119Q390390FLS2_119_390x390   8
#define AM165Q348442FLS_165_348x442   9

#define CURRENT_SCREEN_SIZE AM200Q460460LK_200_460x460 //设置成你用屏幕型号

#if CURRENT_SCREEN_SIZE == AM196Q410502LK_196_410x502
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              410
  #define EXAMPLE_LCD_V_RES              502
  #define EXAMPLE_LCD_X_GAP              22
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x29, (uint8_t []){0x00}, 0, 60},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x58, (uint8_t []){0x07}, 1, 10},
  };

#elif CURRENT_SCREEN_SIZE == AM178Q368448LK_178_368x448
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              368
  #define EXAMPLE_LCD_V_RES              448
  #define EXAMPLE_LCD_X_GAP              16
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CHSC6417_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x29, (uint8_t []){0x00}, 0, 60},
    {0x51, (uint8_t []){0xA0}, 1, 0},
    {0x58, (uint8_t []){0x07}, 1, 10},
  };

#elif CURRENT_SCREEN_SIZE == AM151Q466466LK_151_466x466_C
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              466
  #define EXAMPLE_LCD_V_RES              466
  #define EXAMPLE_LCD_X_GAP              6
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x51, (uint8_t []){0xA0}, 1, 0},
    {0x58, (uint8_t []){0x07}, 1, 10},
  };

#elif CURRENT_SCREEN_SIZE == AM160Q480480LK_160_480x480_C
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              480
  #define EXAMPLE_LCD_V_RES              480
  #define EXAMPLE_LCD_X_GAP              0
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CHSC6417_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xF0, (uint8_t []){0x50}, 1, 0},
    {0xB1, (uint8_t []){0x78,0x70}, 2, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0x36, (uint8_t []){0x00}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x64, (uint8_t []){0x10}, 1, 0},
    {0x67, (uint8_t []){0x01}, 1, 0},
    {0x68, (uint8_t []){0x31}, 1, 0},
    {0x2A, (uint8_t []){0x00,0x00,0x01,0xdf}, 4, 0},
    {0x2B, (uint8_t []){0x00,0x00,0x01,0xdf}, 4, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x29, (uint8_t []){0x00}, 0, 120},
  };

#elif CURRENT_SCREEN_SIZE == AM201Q240296LK_201_240x296
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              240
  #define EXAMPLE_LCD_V_RES              296
  #define EXAMPLE_LCD_X_GAP              0
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST816_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
      {0xFE, (uint8_t []){0x00}, 1, 0},
      {0xC4, (uint8_t []){0x80}, 1, 0},
      {0x35, (uint8_t []){0x00}, 1, 0},
    #if LV_COLOR_DEPTH == 16
      {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
      {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
      {0x53, (uint8_t []){0x20}, 1, 0},
      {0x51, (uint8_t []){0xFF}, 1, 0},
      {0x63, (uint8_t []){0xFF}, 1, 0},
      {0x2A, (uint8_t []){0x00,0x00,0x00,0xEF}, 4, 0},
      {0x2B, (uint8_t []){0x00,0x00,0x01,0x27}, 4, 0},
      {0x11, (uint8_t []){0x00}, 0, 80},
      {0x29, (uint8_t []){0x00}, 0, 10},
  };

#elif CURRENT_SCREEN_SIZE == AM200Q460460LK_200_460x460
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_46)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_16) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_17)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_18)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_8)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_3)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_9)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_11)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_12)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_14)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_13)
#endif

  #define EXAMPLE_LCD_H_RES              460
  #define EXAMPLE_LCD_V_RES              460
  #define EXAMPLE_LCD_X_GAP              10
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0xBF}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x6F}, 4, 0},
    {0x29, (uint8_t []){0x00}, 0, 60},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x58, (uint8_t []){0x07}, 1, 10},
  };

#elif CURRENT_SCREEN_SIZE == AM160Q320360ZS_160_320x360
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              320
  #define EXAMPLE_LCD_V_RES              360
  #define EXAMPLE_LCD_X_GAP              0
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         true
  #define EXAMPLE_TOUCH_MIRROR_Y         true
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0x3F}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x67}, 4, 0},
    {0x11, (uint8_t []){0x00}, 0, 60},
    {0x29, (uint8_t []){0x00}, 0, 0},
  };

#elif CURRENT_SCREEN_SIZE == AM119Q390390FLS2_119_390x390
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              390
  #define EXAMPLE_LCD_V_RES              390
  #define EXAMPLE_LCD_X_GAP              0
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0x85}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0x85}, 4, 0},
    {0x11, (uint8_t []){0x00}, 0, 60},
    {0x29, (uint8_t []){0x00}, 0, 0},
  };

#elif CURRENT_SCREEN_SIZE == AM165Q348442FLS_165_348x442
  #define EXAMPLE_PIN_NUM_LCD_CS            (GPIO_NUM_14)
  #define EXAMPLE_PIN_NUM_LCD_PCLK          (GPIO_NUM_9) 
  #define EXAMPLE_PIN_NUM_LCD_DATA0         (GPIO_NUM_10)
  #define EXAMPLE_PIN_NUM_LCD_DATA1         (GPIO_NUM_11)
  #define EXAMPLE_PIN_NUM_LCD_DATA2         (GPIO_NUM_12)
  #define EXAMPLE_PIN_NUM_LCD_DATA3         (GPIO_NUM_13)
  #define EXAMPLE_PIN_NUM_LCD_RST           (GPIO_NUM_15)

#if EXAMPLE_USE_TOUCH
#define EXAMPLE_PIN_NUM_TOUCH_SCL         (GPIO_NUM_42)
#define EXAMPLE_PIN_NUM_TOUCH_SDA         (GPIO_NUM_41)
#define EXAMPLE_PIN_NUM_TOUCH_RST         (GPIO_NUM_40)
#define EXAMPLE_PIN_NUM_TOUCH_INT         (GPIO_NUM_39)
#endif

  #define EXAMPLE_LCD_H_RES              348
  #define EXAMPLE_LCD_V_RES              442
  #define EXAMPLE_LCD_X_GAP              6
  #define EXAMPLE_LCD_Y_GAP              0
  #define EXAMPLE_TOUCH_MIRROR_X         false
  #define EXAMPLE_TOUCH_MIRROR_Y         false
  #define TOUCH_IC_CONFIG                CST820_ID
  #define AMOLED_QSPI_MODE               0
  #define AMOLED_QSPI_MAX_PCLK           40 * 1000 * 1000
  #define EXAMPLE_LVGL_BUF_HEIGHT        (EXAMPLE_LCD_V_RES / 10)
  static const qspi_amoled_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xFE, (uint8_t []){0x00}, 1, 0},
    {0xC4, (uint8_t []){0x80}, 1, 0},
    #if LV_COLOR_DEPTH == 16
    {0x3A, (uint8_t []){0x55}, 1, 0},
    #elif LV_COLOR_DEPTH == 24
    {0x3A, (uint8_t []){0x77}, 1, 0},
    #endif
    {0x35, (uint8_t []){0x00}, 1, 0},
    {0x53, (uint8_t []){0x20}, 1, 0},
    {0x51, (uint8_t []){0xFF}, 1, 0},
    {0x63, (uint8_t []){0xFF}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x06, 0x01, 0x61}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0xB9}, 4, 0},
    {0x11, (uint8_t []){0x00}, 0, 60},
    {0x29, (uint8_t []){0x00}, 0, 0},
  };

#else
  #error "Unsupported screen size"
#endif

#if EXAMPLE_USE_TOUCH
#if TOUCH_IC_CONFIG == CST816_ID
#include "esp_lcd_touch_cst816.h"
#define TOUCH_IO_I2C_CONFIG    ESP_LCD_TOUCH_IO_I2C_CST816_CONFIG
#define esp_lcd_touch_new_i2c  esp_lcd_touch_new_i2c_cst816
#elif TOUCH_IC_CONFIG == CST820_ID
#include "esp_lcd_touch_cst820.h"
#define TOUCH_IO_I2C_CONFIG    ESP_LCD_TOUCH_IO_I2C_CST820_CONFIG  
#define esp_lcd_touch_new_i2c  esp_lcd_touch_new_i2c_cst820
#elif TOUCH_IC_CONFIG == CHSC6417_ID
#include "esp_lcd_touch_chsc6417.h"
#define TOUCH_IO_I2C_CONFIG    ESP_LCD_TOUCH_IO_I2C_CHSC6417_CONFIG
#define esp_lcd_touch_new_i2c  esp_lcd_touch_new_i2c_chsc6417
#endif
extern esp_lcd_touch_handle_t tp;
#endif
