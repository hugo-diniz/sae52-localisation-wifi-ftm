/*
 * SAE52 – Tag FTM (initiateur)
 *
 * 1. Se connecte au réseau d'accès et au broker MQTTS.
 * 2. En boucle : scanne les ancres (SSID préfixé et répondeur FTM actif),
 *    lance une session FTM vers chacune, puis publie la distance en JSON sur
 *    sae52/ftm/<tag>/distance
 *
 * Prévu pour ESP-IDF >= 5.1 (champ use_get_report_api). Pas encore testé sur carte.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "sdkconfig.h"
#include "esp_chip_info.h"
#include "xiao_antenna.h"

static const char *TAG = "tag";

#define BIT_WIFI_UP   BIT0
#define BIT_MQTT_UP   BIT1
#define BIT_FTM_DONE  BIT2
#define MAX_ANCHORS   8

extern const char ca_crt_start[] asm("_binary_ca_crt_start");

static EventGroupHandle_t s_events;
static esp_mqtt_client_handle_t s_mqtt;
static wifi_event_ftm_report_t s_report;   /* copie du dernier rapport FTM */

/* ---------- Événements Wi-Fi / IP ---------- */
static void on_wifi(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(s_events, BIT_WIFI_UP);
        ESP_LOGW(TAG, "Wi-Fi perdu, reconnexion…");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_events, BIT_WIFI_UP);
        ESP_LOGI(TAG, "Adresse IP obtenue");
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_FTM_REPORT) {
        memcpy(&s_report, data, sizeof(s_report));
        xEventGroupSetBits(s_events, BIT_FTM_DONE);
    }
}

/* ---------- MQTT ---------- */
static void on_mqtt(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == MQTT_EVENT_CONNECTED) {
        xEventGroupSetBits(s_events, BIT_MQTT_UP);
        ESP_LOGI(TAG, "Connecté au broker");
    } else if (id == MQTT_EVENT_DISCONNECTED) {
        xEventGroupClearBits(s_events, BIT_MQTT_UP);
        ESP_LOGW(TAG, "Broker déconnecté");
    }
}

static void mqtt_start(void)
{
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = CONFIG_TAG_MQTT_URI,
        .broker.verification.certificate = ca_crt_start,
        .credentials.username = CONFIG_TAG_MQTT_USER,
        .credentials.client_id = CONFIG_TAG_ID,
        .credentials.authentication.password = CONFIG_TAG_MQTT_PASSWORD,
    };
    s_mqtt = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, on_mqtt, NULL);
    esp_mqtt_client_start(s_mqtt);
}

/* ---------- FTM ---------- */
static bool ftm_measure(const wifi_ap_record_t *ap)
{
    wifi_ftm_initiator_cfg_t cfg = {
        .frm_count = CONFIG_TAG_FTM_FRAME_COUNT,
        .burst_period = CONFIG_TAG_FTM_BURST_PERIOD,
        .channel = ap->primary,
        .use_get_report_api = true,   /* pas de tampon de rapport à libérer */
    };
    memcpy(cfg.resp_mac, ap->bssid, 6);

    xEventGroupClearBits(s_events, BIT_FTM_DONE);
    if (esp_wifi_ftm_initiate_session(&cfg) != ESP_OK) {
        ESP_LOGW(TAG, "Session FTM refusée pour %s", ap->ssid);
        return false;
    }
    EventBits_t b = xEventGroupWaitBits(s_events, BIT_FTM_DONE, pdTRUE, pdFALSE,
                                        pdMS_TO_TICKS(3000));
    if (!(b & BIT_FTM_DONE)) {
        esp_wifi_ftm_end_session();
        ESP_LOGW(TAG, "Délai FTM dépassé pour %s", ap->ssid);
        return false;
    }
    return true;
}

static void publish_distance(const wifi_ap_record_t *ap)
{
    const char *anchor_id = (const char *)ap->ssid + strlen(CONFIG_TAG_ANCHOR_SSID_PREFIX);
    char topic[64], payload[200];
    snprintf(topic, sizeof(topic), "sae52/ftm/%s/distance", CONFIG_TAG_ID);
    snprintf(payload, sizeof(payload),
             "{\"anchor\":\"%s\",\"bssid\":\"" MACSTR "\",\"dist_cm\":%lu,"
             "\"rtt_ns\":%lu,\"rssi\":%d,\"status\":%d,\"ts\":%lld}",
             anchor_id, MAC2STR(ap->bssid), (unsigned long)s_report.dist_est,
             (unsigned long)s_report.rtt_est, ap->rssi, s_report.status,
             esp_timer_get_time() / 1000);
    ESP_LOGI(TAG, "%s", payload);
    if (xEventGroupGetBits(s_events) & BIT_MQTT_UP) {
        esp_mqtt_client_publish(s_mqtt, topic, payload, 0, 0, 0);
    }
}

static void measure_task(void *arg)
{
    static wifi_ap_record_t aps[20];
    const size_t prefix_len = strlen(CONFIG_TAG_ANCHOR_SSID_PREFIX);

    for (;;) {
        xEventGroupWaitBits(s_events, BIT_WIFI_UP, pdFALSE, pdTRUE, portMAX_DELAY);

        wifi_scan_config_t scan = { .show_hidden = false };
        if (esp_wifi_scan_start(&scan, true) != ESP_OK) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        uint16_t n = sizeof(aps) / sizeof(aps[0]);
        esp_wifi_scan_get_ap_records(&n, aps);

        int found = 0;
        for (int i = 0; i < n && found < MAX_ANCHORS; i++) {
            if (strncmp((char *)aps[i].ssid, CONFIG_TAG_ANCHOR_SSID_PREFIX, prefix_len) != 0)
                continue;
            /* Sur ESP32-C6, le scan n'affiche pas toujours le drapeau FTM :
               on tente la mesure dans tous les cas. */
            if (!aps[i].ftm_responder) {
                ESP_LOGD(TAG, "%s n'annonce pas le FTM, essai quand même", aps[i].ssid);
            }
            found++;
            if (ftm_measure(&aps[i]) && s_report.status == FTM_STATUS_SUCCESS) {
                publish_distance(&aps[i]);
            } else {
                ESP_LOGW(TAG, "Mesure échouée vers %s (statut %d)", aps[i].ssid, s_report.status);
            }
        }
        if (found == 0) ESP_LOGW(TAG, "Aucune ancre trouvée");
        vTaskDelay(pdMS_TO_TICKS(CONFIG_TAG_CYCLE_MS));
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

    /* Les ESP32-C6 v0.0 et v0.1 ne peuvent pas être initiateurs FTM (errata WIFI-9686). */
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI(TAG, "Révision de la puce : v%d.%d", chip.revision / 100, chip.revision % 100);
    if (chip.model == CHIP_ESP32C6 && chip.revision < 2) {
        ESP_LOGE(TAG, "Cette puce ne peut pas servir de tag FTM : utilisez-la comme ancre.");
    }
#ifdef CONFIG_XIAO_EXTERNAL_ANTENNA
    xiao_select_antenna(true);
#else
    xiao_select_antenna(false);
#endif

    s_events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi, NULL));

    wifi_config_t sta = { 0 };
    strlcpy((char *)sta.sta.ssid, CONFIG_TAG_WIFI_SSID, sizeof(sta.sta.ssid));
    strlcpy((char *)sta.sta.password, CONFIG_TAG_WIFI_PASSWORD, sizeof(sta.sta.password));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta));
    ESP_ERROR_CHECK(esp_wifi_start());

    xEventGroupWaitBits(s_events, BIT_WIFI_UP, pdFALSE, pdTRUE, portMAX_DELAY);
    mqtt_start();
    xTaskCreate(measure_task, "measure", 6144, NULL, 5, NULL);
}
