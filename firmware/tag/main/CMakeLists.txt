idf_component_register(SRCS "tag_main.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_wifi nvs_flash esp_netif esp_event mqtt esp_timer
                       EMBED_TXTFILES "ca.crt")
