idf_component_register(
    SRCS "vpn_mgr.c"
    INCLUDE_DIRS "include"
    REQUIRES
        esp_event
        esp_netif
        nvs_flash
        tailtiny
)
