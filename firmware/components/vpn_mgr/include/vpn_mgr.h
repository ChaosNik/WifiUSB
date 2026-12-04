// Standalone Tailscale-compatible connection lifecycle.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool configured;
    bool connected;
    char ip[16];
} vpn_status_t;

// Starts the tunnel using CONFIG_ML_TAILSCALE_AUTH_KEY.  The Wi-Fi station
// must already have an IPv4 address.  A missing key leaves local features on.
esp_err_t vpn_mgr_start(void);
void vpn_mgr_get_status(vpn_status_t *out);

#ifdef __cplusplus
}
#endif
