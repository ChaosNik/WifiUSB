set(WIREGUARD_DIR "${CMAKE_CURRENT_LIST_DIR}/../tailtiny/components/tailtiny/components/wireguard_lwip")

idf_component_register(
    SRCS
        "${WIREGUARD_DIR}/src/wireguard.c"
        "${WIREGUARD_DIR}/src/wireguardif.c"
        "${WIREGUARD_DIR}/src/crypto.c"
        "${WIREGUARD_DIR}/src/wireguard-platform-esp32.c"
        "${WIREGUARD_DIR}/src/crypto/refc/blake2s.c"
        "${WIREGUARD_DIR}/src/crypto/refc/chacha20.c"
        "${WIREGUARD_DIR}/src/crypto/refc/chacha20poly1305.c"
        "${WIREGUARD_DIR}/src/crypto/refc/poly1305-donna.c"
        "${WIREGUARD_DIR}/src/crypto/refc/x25519.c"
    INCLUDE_DIRS "${WIREGUARD_DIR}/src" "${WIREGUARD_DIR}/src/crypto/refc"
    REQUIRES lwip esp_timer)

target_compile_definitions(${COMPONENT_LIB} PRIVATE WIREGUARD_CRYPTO_REFC=1)
set_source_files_properties("${WIREGUARD_DIR}/src/crypto/refc/x25519.c"
    PROPERTIES COMPILE_FLAGS "-Wno-stringop-overread")
