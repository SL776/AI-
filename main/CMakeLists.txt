idf_component_register(
    SRCS "main.c"
         "pong_app.c"
         "pong_model.c"
         "pong_proto.c"
         "pong_link.c"
         "pong_ui.c"
         "pong_sound.c"
         "demo_radio.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_event esp_hw_support esp_netif esp_timer esp_wifi nvs_flash lwip
)
