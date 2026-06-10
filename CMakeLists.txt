
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

cmake_path(APPEND conf_file_path ${CMAKE_CURRENT_LIST_DIR} ${board} prj.conf)
set(CONF_FILE ${conf_file_path} ${CONF_FILE})
include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(Project_Klok_V1 LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH)


include(${board}/board_files.cmake)
include(${SdkRootDirPath}/CMakeLists.txt)


mcux_add_source(
    SOURCES output/main.c
            serial/serial.c 
            serial/serial.h
            serial/retarget.c
            serial/serial_lpuart2.c
            serial/serial_lpuart2.h
            leds/leds.c
            leds/leds.h
            fifo/fifo.c
            fifo/fifo.h
            encoder_KY040/encoder_KY040.c
            encoder_KY040/encoder_KY040.h
            interrupt/lpi2c.c
            interrupt/lpi2c.h
            temp_p3t1755/temp_p3t1755.c
            temp_p3t1755/temp_p3t1755.h
            oled_ssd1309/oled_ssd1309.c
            oled_ssd1309/oled_ssd1309.h
            oled_ssd1309/fonts.c
            oled_ssd1309/fonts.h
            oled_ssd1309/bitmaps.c
            oled_ssd1309/bitmaps.h
            oled_ssd1309/animations.c
            oled_ssd1309/animations.h
            UI/Menu.c
            UI/Menu.h
            distance_sensor/distance.c
            distance_sensor/distance.h
            lptimer/lptimer.c
            lptimer/lptimer.h
            unix/unixDecode.c
            unix/unixDecode.h
            match_interrupt/ctimer.c
            match_interrupt/ctimer.h
            clock_update/clock_update.c
            clock_update/clock_update.h

)
mcux_add_include(INCLUDES 
                    output
                    serial
                    leds
                    fifo
                    encoder_KY040
                    interrupt
                    temp_p3t1755
                    oled_ssd1309
                    UI
                    distance_sensor
                    lptimer
                    unix
                    match_interrupt
                    clock_update
)

mcux_add_armgcc_configuration(
    CC "-u _printf_float"
)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)



