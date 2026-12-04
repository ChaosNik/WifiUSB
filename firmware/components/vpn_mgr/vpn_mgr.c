#include "vpn_mgr.h"

#include <string.h>

#include "esp_log.h"
#include "sdkconfig.h"
#include "tailtiny.h"

static const char *TAG = "vpn_mgr";
static tailtiny_t *s_tunnel;
static vpn_status_t s_status;

static void state_changed(tailtiny_t *tunnel, tailtiny_state_t state,
                          void *user_data)
{
    (void)user_data;
    s_status.connected = state == ML_STATE_CONNECTED;
    s_status.ip[0] = '\0';

    if (s_status.connected) {
        tailtiny_ip_to_str(tailtiny_get_vpn_ip(tunnel), s_status.ip);
        ESP_LOGI(TAG, "Tailnet connected: %s", s_status.ip);
    } else {
        ESP_LOGI(TAG, "Tailnet state: %d", (int)state);
    }
}

esp_err_t vpn_mgr_start(void)
{
    if (s_tunnel != NULL) {
        return ESP_OK;
    }

    memset(&s_status, 0, sizeof(s_status));
    if (CONFIG_ML_TAILSCALE_AUTH_KEY[0] == '\0') {
        ESP_LOGW(TAG, "No Tailscale auth key configured; tunnel disabled");
        return ESP_ERR_NOT_FOUND;
    }

    s_status.configured = true;
    const tailtiny_config_t config = {
        .auth_key = CONFIG_ML_TAILSCALE_AUTH_KEY,
        .device_name = CONFIG_ML_DEVICE_NAME,
        .enable_derp = true,
        .enable_stun = true,
        .enable_disco = true,
        .max_peers = CONFIG_ML_MAX_PEERS,
    };

    s_tunnel = tailtiny_init(&config);
    if (s_tunnel == NULL) {
        return ESP_ERR_NO_MEM;
    }

    tailtiny_set_state_callback(s_tunnel, state_changed, NULL);
    esp_err_t ret = tailtiny_start(s_tunnel);
    if (ret != ESP_OK) {
        tailtiny_destroy(s_tunnel);
        s_tunnel = NULL;
    }
    return ret;
}

void vpn_mgr_get_status(vpn_status_t *out)
{
    if (out != NULL) {
        *out = s_status;
    }
}
