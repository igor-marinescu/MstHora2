cmake_minimum_required(VERSION 3.13)

# Optional: choose the board (pico, pico_w, pico2, pico2_w). Default is pico.
#set(PICO_BOARD pico CACHE STRING "Board type")
set(PICO_BOARD pico2 CACHE STRING "Board type")

# Must come BEFORE project()
include(pico_sdk_import.cmake)

project(test_uart_oled C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialise the SDK
pico_sdk_init()

# -----------------------------------------------------------------------------
# Serial interface used by in_out (logging + CLI):
#   UART - own interrupt driven driver uart_drv.c (uart0, GP0/GP1)
#   USB  - pico_stdio_usb (USB CDC virtual COM port)
# Select at configure time, e.g.:  cmake -B build -DIO_INTERFACE=USB
# (the value is cached; pass -DIO_INTERFACE=UART to switch back)
# -----------------------------------------------------------------------------
set(IO_INTERFACE "UART" CACHE STRING "Serial interface for in_out/CLI: UART or USB")
set_property(CACHE IO_INTERFACE PROPERTY STRINGS UART USB)
string(TOUPPER "${IO_INTERFACE}" IO_INTERFACE)
if (NOT IO_INTERFACE STREQUAL "UART" AND NOT IO_INTERFACE STREQUAL "USB")
    message(FATAL_ERROR "IO_INTERFACE must be UART or USB (got '${IO_INTERFACE}')")
endif ()
message(STATUS "in_out serial interface: ${IO_INTERFACE}")

#add_executable(test_uart_oled
#    main.c
#)
add_executable(test_uart_oled)
target_sources(test_uart_oled PRIVATE
        utils.c utils.h
        in_out.c in_out.h
        cli.c cli.h
        spi_drv_dma.c spi_drv_dma.h 
        fonts.c fonts.h 
        display.c display.h 
        datetime_utils.c datetime_utils.h
        ustime.c ustime.h
        i2c_drv.c i2c_drv.h 
        i2c_rtc.c i2c_rtc.h 
        digits.c digits.h 
        main.c
        )

# Libraries you use: pico_stdlib is the base. Add more as needed.
target_link_libraries(test_uart_oled
    pico_stdlib
    hardware_spi
    hardware_dma
    hardware_i2c
    pico_aon_timer
    # hardware_i2c hardware_spi hardware_pwm hardware_adc hardware_pio ...
    # pico_cyw43_arch_none   (Pico W onboard LED / WiFi)
    # pico_multicore
)

# Interface specific sources / stdio configuration.
# stdio_uart stays disabled in both cases: in UART mode uart0 is owned by uart_drv.
if (IO_INTERFACE STREQUAL "USB")
    target_compile_definitions(test_uart_oled PRIVATE IO_USE_USB=1)
    pico_enable_stdio_usb(test_uart_oled 1)
    # Optional: wait (max. N ms) at startup for the host to open the COM port,
    # so the first messages are not lost (-1 = wait forever).
    #target_compile_definitions(test_uart_oled PRIVATE PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=3000)
else ()
    target_sources(test_uart_oled PRIVATE uart_drv.c uart_drv.h)
    target_compile_definitions(test_uart_oled PRIVATE IO_USE_USB=0)
    pico_enable_stdio_usb(test_uart_oled 0)
endif ()
pico_enable_stdio_uart(test_uart_oled 0)

# Generate .uf2, .hex, .bin, .dis in addition to .elf
pico_add_extra_outputs(test_uart_oled)

# -----------------------------------------------------------------------------
# "flash" target: build, then load the firmware with picotool.
#   cmake --build build --target flash      (or: make flash  in build/)
#
# -f  reboots the running firmware into BOOTSEL via USB (needs stdio_usb, see
#     above) - no need to press the BOOTSEL button.
# -v  verifies the flash contents after loading.
# -x  starts the new firmware after loading.
# -----------------------------------------------------------------------------
if (TARGET picotool)
    # Pico SDK 2.x builds/finds picotool itself
    set(PICOTOOL_CMD $<TARGET_FILE:picotool>)
else ()
    find_program(PICOTOOL_CMD picotool)
endif ()

if (PICOTOOL_CMD)
    add_custom_target(flash
        COMMAND ${PICOTOOL_CMD} load -f -v -x $<TARGET_FILE:test_uart_oled>
        DEPENDS test_uart_oled
        COMMENT "Flashing test_uart_oled with picotool"
        USES_TERMINAL
    )
else ()
    message(WARNING "picotool not found - 'flash' target not available")
endif ()
