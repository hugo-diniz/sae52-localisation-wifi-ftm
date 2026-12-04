/*
 * SAE52 – Ancre FTM
 * Démarre un point d'accès avec le répondeur FTM (802.11mc) activé.
 * Le SSID vaut <préfixe><ID>, par ex. "SAE52-FTM-A1".
 */
#include <string.h>
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_mac.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "xiao_antenna.h"

static const char *TAG = "anchor";

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *e = data;
        ESP_LOGI(TAG, "Station " MACSTR " associée", MAC2STR(e->mac));
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t *e = data;
        ESP_LOGI(TAG, "Station " MACSTR " partie", MAC2STR(e->mac));
    }
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

#ifdef CONFIG_XIAO_EXTERNAL_ANTENNA
    xiao_select_antenna(true);
#else
    xiao_select_antenna(false);
#endif
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               wifi_event_handler, NULL));

    wifi_config_t ap = {
        .ap = {
            .channel = CONFIG_ANCHOR_CHANNEL,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .ftm_responder = true,          /* point clé : active le répondeur FTM */
        },
    };
    snprintf((char *)ap.ap.ssid, sizeof(ap.ap.ssid), "%s%s",
             CONFIG_ANCHOR_SSID_PREFIX, CONFIG_ANCHOR_ID);
    ap.ap.ssid_len = strlen((char *)ap.ap.ssid);
    strlcpy((char *)ap.ap.password, CONFIG_ANCHOR_PASSWORD, sizeof(ap.ap.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());

    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_AP, mac);
    ESP_LOGI(TAG, "Ancre %s prête : SSID=%s canal=%d BSSID=" MACSTR,
             CONFIG_ANCHOR_ID, ap.ap.ssid, CONFIG_ANCHOR_CHANNEL, MAC2STR(mac));

    /* Calibration : décalage à ajuster après les mesures de l'étape 3 (en cm). */
    /* esp_wifi_ftm_resp_set_offset(0); */
}
