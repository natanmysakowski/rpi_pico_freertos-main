add_library(gps_biblioteka STATIC
    src/gps_biblioteka.c
)

target_include_directories(gps_biblioteka PUBLIC include)

target_link_libraries(gps_biblioteka PUBLIC
    pico_stdlib
    hardware_i2c
)