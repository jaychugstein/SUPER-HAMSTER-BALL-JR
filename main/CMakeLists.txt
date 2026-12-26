idf_component_register(SRCS "main.c" "hw.c" "game.c" "render.c" "gfx.c" "text.c" INCLUDE_DIRS "."
                       REQUIRES esp_driver_i2c esp_driver_gpio esp_driver_rmt esp_driver_i2s nvs_flash esp_timer app_update esp_partition)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-unused-function -Wno-unused-const-variable)
# for a test build with every level open and its version on the title screen, add this line back:
# target_compile_definitions(${COMPONENT_LIB} PRIVATE TEST_OPEN=1 VERSION="test")
