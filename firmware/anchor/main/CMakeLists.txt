idf_component_register(SRCS "anchor_main.c"
                       INCLUDE_DIRS "." "../.."
                       REQUIRES esp_driver_gpio esp_wifi nvs_flash esp_netif esp_event)
