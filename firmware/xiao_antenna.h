/*
 * XIAO ESP32-C6 : choix de l'antenne (commun ancre / tag).
 * GPIO3 = alimentation du commutateur RF (actif à l'état bas)
 * GPIO14 = choix de l'antenne : bas = antenne céramique intégrée, haut = connecteur U.FL
 * Toutes les cartes doivent utiliser la même antenne, sinon la calibration ne vaut plus.
 */
#pragma once
#include "driver/gpio.h"
#include "esp_log.h"

static inline void xiao_select_antenna(bool external)
{
    gpio_reset_pin(GPIO_NUM_3);
    gpio_reset_pin(GPIO_NUM_14);
    gpio_set_direction(GPIO_NUM_3, GPIO_MODE_OUTPUT);
    gpio_set_direction(GPIO_NUM_14, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_3, 0);
    gpio_set_level(GPIO_NUM_14, external ? 1 : 0);
    ESP_LOGI("xiao", "Antenne %s", external ? "externe (U.FL)" : "intégrée");
}
