#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_log.h"

#define NUM_LEDS 6
#define UART_BUF_SIZE 128
#define MAX_DUTY 8192 // 13-bit resolution for LEDC

int ledPins[NUM_LEDS] = {
    2, 4, 5, 
    18, 19, 21, 
    
};

static const char *TAG = "LED_Control";
int delay_ms = 0;


void init_pwm_leds() 
{
    // Configure 3 timers (for 3 columns)
    for (int timer = 0; timer < 3; timer++) {
        ledc_timer_config_t ledc_timer = {
            .speed_mode       = LEDC_LOW_SPEED_MODE,
            .timer_num        = (ledc_timer_t)timer,
            .duty_resolution  = LEDC_TIMER_13_BIT,
            .freq_hz          = 5000,
            .clk_cfg          = LEDC_AUTO_CLK
        };
        ledc_timer_config(&ledc_timer);
    }

    // Configure 6 unique channels, 2 LEDs per timer/column
    for (int i = 0; i < NUM_LEDS; i++) {
        int column = i % 3; // column: 0, 1, 2

        ledc_channel_config_t ledc_channel = {
            .channel    = (ledc_channel_t)i,  // Unique channel 0–5
            .duty       = 0,
            .gpio_num   = ledPins[i],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .hpoint     = 0,
            .timer_sel  = (ledc_timer_t)column // Timer 0,1,2 reused per column
        };

        ledc_channel_config(&ledc_channel);
    }
}



void set_brightness(int index, int percent) {
    if (index < 0 || index >= NUM_LEDS) return;

    uint32_t duty = (percent * MAX_DUTY) / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)index, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)index);

    long now = esp_timer_get_time(); // in microseconds
    printf("LED[%d] -> %d%% (duty=%ld) at %ld us\n", index, percent, duty, now);
}

void app_main(void) {
    esp_log_level_set(TAG, ESP_LOG_INFO);

    init_pwm_leds();

    char line[UART_BUF_SIZE];
    int brightness[NUM_LEDS] = {0};
    int delay_ms = 0;

    while (1)
    {
        printf("\nEnter %d brightness values and delay (ms):\n", NUM_LEDS);

        while (fgets(line, sizeof(line), stdin) == NULL) {
            vTaskDelay(100 / portTICK_PERIOD_MS);
        }

        char *token = strtok(line, " \t\n");
        int i = 0;
        while (token != NULL && i <= NUM_LEDS) {
            int val = atoi(token);
            if (i < NUM_LEDS) {
                brightness[i++] = val;
            } else {
                delay_ms = val;
            }
            token = strtok(NULL, " \t\n");
        }

        if (i != NUM_LEDS || delay_ms <= 0) {
            ESP_LOGE(TAG, "❌ Invalid input! Provide %d brightness values + 1 delay.", NUM_LEDS);
            continue;
        }

        for (int j = 0; j < NUM_LEDS; j++) {
            set_brightness(j, brightness[j]);
        }

        printf("🕓 Waiting for %d ms...\n", delay_ms);
        vTaskDelay(delay_ms / portTICK_PERIOD_MS);

        // Turn off all LEDs
        for (int j = 0; j < NUM_LEDS; j++) {
            set_brightness(j, 0);
        }

        printf("✅ LEDs turned off.\n");
    }
    
}