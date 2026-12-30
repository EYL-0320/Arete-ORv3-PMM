cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME Arete-ORv3-PowerX)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Relink when PMM flash memory layout changes
set_property(
    TARGET ${CMAKE_PROJECT_NAME}
    APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/STM32H563xx_PMM_FLASH.ld"
)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    App/Src/app_main.c
    BSP/Src/bsp_timer.c
    BSP/Src/bsp_board.c
    BSP/Src/bsp_uart.c
    BSP/Src/bsp_i2c.c
    BSP/Src/bsp_gpio.c
    BSP/Src/bsp_adc.c
    BSP/Src/bsp_flash.c
    Device/Src/device_manager.c

    # Phase 02B: Generic ring buffer
    Common/Src/ring_buffer.c

    # Phase 02B: BSP UART transport support
    BSP/Src/bsp_uart_io.c
    BSP/Src/bsp_uart_event.c
    BSP/Src/bsp_uart_quiescence.c

    # Phase 02B: UART transport
    Transport/Src/uart_transport.c
    Transport/Src/uart_transport_hw.c
    Transport/Src/uart_transport_event.c
    Transport/Src/uart_transport_timeout.c

    # Phase 03: Tracked UART TX operations
    Transport/Src/uart_transport_tx_token.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    App/Inc
    BSP/Inc
    Device/Inc
    Common/Inc
    Transport/Inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# Generate BIN and HEX after firmware build
add_custom_command(
    TARGET ${CMAKE_PROJECT_NAME}
    POST_BUILD

    COMMAND ${CMAKE_OBJCOPY}
        -O binary
        $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
        ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin

    COMMAND ${CMAKE_OBJCOPY}
        -O ihex
        $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
        ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.hex

    COMMENT "Generating firmware BIN and HEX files"
)

# ============================================================
# Phase 03 - Modbus RTU software protocol layer
# Compiled but not activated by Application.
# Hardware timing provider remains unqualified.
# ============================================================

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_crc16.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_rtu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_timing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_function.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_server.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_exception.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_frame_assembler.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_tx_guard.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_transport_binding.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_rx_adapter.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Src/modbus_client_runtime.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Modbus/Inc"
)

# End Phase 03 Modbus integration


# USER CODE BEGIN DaisyChain
# Phase04 A Track: compile-only identity foundation.
# No hardware provider, wire protocol or runtime activation.

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_identity.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_node.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_monitor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_runtime.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Inc
)

# USER CODE END DaisyChain

# USER CODE BEGIN DaisyChainB
# Protocol-independent address candidate modules.
# Production address allocation remains disabled.
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_address.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_topology.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_allocation.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Protocol/DaisyChain/Src/daisy_address_runtime.c
)
# USER CODE END DaisyChainB

# PMM FreeRTOS integration (vendor kernel V11.1.0).
# Explicit OFF preserves the original bare-metal build.
option(PMM_USE_FREERTOS "Run PMM using FreeRTOS" ON)
if(PMM_USE_FREERTOS)
    set(FREERTOS_PORT GCC_ARM_CM33_NTZ_NONSECURE)
    # Static-only configuration: no heap_x implementation.
    unset(FREERTOS_HEAP CACHE)
    unset(FREERTOS_HEAP)
    add_library(freertos_config INTERFACE)
    target_include_directories(freertos_config INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/RTOS/Inc")
    add_subdirectory(Middlewares/Third_Party/FreeRTOS-Kernel)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE
        RTOS/Src/pmm_rtos.c
        RTOS/Src/pmm_hal_timebase.c)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE PMM_USE_FREERTOS=1)
    target_compile_definitions(STM32_Drivers PRIVATE PMM_USE_FREERTOS=1)
    target_link_libraries(${CMAKE_PROJECT_NAME} freertos_kernel)
else()
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE PMM_USE_FREERTOS=0)
endif()
