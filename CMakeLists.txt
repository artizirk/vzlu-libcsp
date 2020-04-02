cmake_minimum_required(VERSION 3.10)

project(lib-csp)

set(CSP_ARCH "posix" CACHE STRING "Platform: freertos,posix,windows,macos")
set(CSP_FREERTOS OFF CACHE INTERNAL "Platform is FreeRTOS")
set(CSP_POSIX    OFF CACHE INTERNAL "Platform is POSIX")
set(CSP_WINDOWS  OFF CACHE INTERNAL "Platform is Windows")
set(CSP_MACOSX   OFF CACHE INTERNAL "Platform is MacOS")

# Translate architecture to individual flags
if(CSP_ARCH STREQUAL "freertos")
    set(CSP_FREERTOS ON)
elseif(CSP_ARCH STREQUAL "posix")
    set(CSP_POSIX ON)
elseif(CSP_ARCH STREQUAL "windows")
    set(CSP_WINDOWS ON)
elseif(CSP_ARCH STREQUAL "macos")
    set(CSP_MACOSX ON)
else()
    message(FATAL_ERROR "Bad CSP_ARCH value!")
endif()


set(CSP_DEBUG    ON  CACHE BOOL "Debug logging enabled")
set(CSP_USE_EXTERNAL_DEBUG OFF  CACHE BOOL "Do not use the bundled csp_debug.c (logging implemented externally)")
set(CSP_LOG_LEVEL "debug" CACHE STRING "Logging level: debug, info, warn, error")
set(CSP_LOG_LEVEL_DEBUG OFF CACHE INTERNAL "Enable debug level logging")
set(CSP_LOG_LEVEL_INFO  OFF CACHE INTERNAL "Enable info level logging")
set(CSP_LOG_LEVEL_WARN  OFF CACHE INTERNAL "Enable warn level logging")
set(CSP_LOG_LEVEL_ERROR OFF CACHE INTERNAL "Enable error level logging")

# Expand CSP_LOG_LEVEL to individual flags
if(CSP_LOG_LEVEL STREQUAL "debug")
    set(CSP_LOG_LEVEL_DEBUG ON)
    set(CSP_LOG_LEVEL_INFO  ON)
    set(CSP_LOG_LEVEL_WARN  ON)
    set(CSP_LOG_LEVEL_ERROR ON)
elseif(CSP_LOG_LEVEL STREQUAL "info")
    set(CSP_LOG_LEVEL_INFO  ON)
    set(CSP_LOG_LEVEL_WARN  ON)
    set(CSP_LOG_LEVEL_ERROR ON)
elseif(CSP_LOG_LEVEL STREQUAL "warn")
    set(CSP_LOG_LEVEL_WARN  ON)
    set(CSP_LOG_LEVEL_ERROR ON)
elseif(CSP_LOG_LEVEL STREQUAL "error")
    set(CSP_LOG_LEVEL_ERROR ON)
else()
    message(FATAL_ERROR "Bad CSP_LOG_LEVEL value!")
endif()


set(CSP_USE_RDP     ON  CACHE BOOL "Support RDP")
set(CSP_USE_RDP_FAST_CLOSE ON  CACHE BOOL "Use RDP fast close mode (if RDP used)")
set(CSP_USE_CRC32   ON  CACHE BOOL "Support CRC32")
set(CSP_USE_HMAC    ON  CACHE BOOL "Support HMAC")
set(CSP_USE_XTEA    ON  CACHE BOOL "Support XTEA")
set(CSP_USE_PROMISC ON  CACHE BOOL "Support promiscuous mode")
set(CSP_USE_QOS     ON  CACHE BOOL "Support QoS")
set(CSP_USE_DEDUP   ON  CACHE BOOL "Use deduplication")

set(CSP_USE_CIDR_RTABLE ON CACHE BOOL "Use CIDR routing table (OFF = static)")

set(CSP_USE_IFC_I2C  ON  CACHE BOOL "Use I2C interface")

set(CSP_USE_IFC_KISS ON  CACHE BOOL "Use KISS interface")
set(CSP_DRIVER_CAN   "socketcan" CACHE STRING "Built-in CAN driver: none,socketcan")

set(CSP_USE_IFC_CAN  ON  CACHE BOOL "Use CAN interface")
set(CSP_DRIVER_USART "linux"     CACHE STRING "Built-in USART driver for KISS: none,linux,windows")


# Always included CSP files
file(GLOB CSP_SOURCES
        "src/csp_bridge.c"
        "src/csp_buffer.c"
        "src/csp_conn.c"
        "src/csp_endian.c"
        "src/csp_hex_dump.c"
        "src/csp_iflist.c"
        "src/csp_init.c"
        "src/csp_io.c"
        "src/csp_port.c"
        "src/csp_qfifo.c"
        "src/csp_route.c"
        "src/csp_service_handler.c"
        "src/csp_services.c"
        "src/csp_sfp.c"
        "src/arch/csp_system.c"
        "src/arch/csp_time.c"
        "src/interfaces/csp_if_lo.c"
        "src/rtable/csp_rtable.c"
        "src/transport/csp_udp.c"
)

# Optional compilation (use to save space in embedded)
if(CSP_DEBUG)
    list(APPEND CSP_SOURCES "src/csp_debug.c")
endif()

if(CSP_USE_HMAC)
    list(APPEND CSP_SOURCES "src/crypto/csp_hmac.c")
    list(APPEND CSP_SOURCES "src/crypto/csp_sha1.c")
endif()

if(CSP_USE_XTEA)
    list(APPEND CSP_SOURCES "src/crypto/csp_xtea.c")
    list(APPEND CSP_SOURCES "src/crypto/csp_sha1.c")
endif()

if(CSP_USE_RDP)
    list(APPEND CSP_SOURCES "src/transport/csp_rdp.c")
endif()

if(CSP_USE_CRC32)
    list(APPEND CSP_SOURCES "src/csp_crc32.c")
endif()

if(CSP_USE_DEDUP)
    list(APPEND CSP_SOURCES "src/csp_dedup.c")
endif()

if(CSP_USE_PROMISC)
    list(APPEND CSP_SOURCES "src/csp_promisc.c")
endif()

# Routing table variant
if(CSP_USE_CIDR_RTABLE)
    list(APPEND CSP_SOURCES "src/rtable/csp_rtable_cidr.c")
else()
    list(APPEND CSP_SOURCES "src/rtable/csp_rtable_static.c")
endif()

# Architecture-specific files
if(CSP_FREERTOS)
    file(GLOB GLOB_RESULT "src/arch/freertos/*.c")
    list(APPEND CSP_SOURCES ${GLOB_RESULT})
elseif(CSP_POSIX)
    file(GLOB GLOB_RESULT "src/arch/posix/*.c")
    list(APPEND CSP_SOURCES ${GLOB_RESULT})
elseif(CSP_WINDOWS)
    file(GLOB GLOB_RESULT "src/arch/windows/*.c")
    list(APPEND CSP_SOURCES ${GLOB_RESULT})
elseif(CSP_MACOSX)
    file(GLOB GLOB_RESULT "src/arch/macosx/*.c")
    list(APPEND CSP_SOURCES ${GLOB_RESULT})
endif()

# CAN driver
if(CSP_USE_IFC_CAN)
    list(APPEND CSP_SOURCES "src/interfaces/csp_if_can.c")
    list(APPEND CSP_SOURCES "src/interfaces/csp_if_can_pbuf.c")

    if(CSP_DRIVER_CAN STREQUAL "socketcan")
        if(NOT CSP_POSIX)
            message(FATAL_ERROR "CSP arch is not Posix, can't use SocketCAN driver!")
        endif()

        list(APPEND CSP_SOURCES "src/drivers/can/can_socketcan.c")
    elseif(CSP_DRIVER_CAN STREQUAL "none")
        # OK
    else()
        message(FATAL_ERROR "Bad CSP_DRIVER_CAN value!")
    endif()
endif()

# I2C driver
if(CSP_USE_IFC_I2C)
    list(APPEND CSP_SOURCES "src/interfaces/csp_if_i2c.c")
endif()

# USART driver
if(CSP_USE_IFC_KISS)
    list(APPEND CSP_SOURCES "src/interfaces/csp_if_kiss.c")

    if(CSP_DRIVER_USART STREQUAL "linux")
        if(NOT CSP_POSIX)
            message(FATAL_ERROR "CSP arch is not Posix, can't use Linux USART driver!")
        endif()

        list(APPEND CSP_SOURCES "src/drivers/usart/usart_linux.c")
    elseif(CSP_DRIVER_USART STREQUAL "windows")
        if(NOT CSP_WINDOWS)
            message(FATAL_ERROR "CSP arch is not Windows, can't use Windows USART driver!")
        endif()

        list(APPEND CSP_SOURCES "src/drivers/usart/usart_windows.c")
    elseif(CSP_DRIVER_USART STREQUAL "none")
        # OK
    else()
        message(FATAL_ERROR "Bad CSP_DRIVER_USART value!")
    endif()
endif()

# Generate config header file
configure_file(
        "include/csp/csp_autoconfig.h.in"
        "include/csp/csp_autoconfig.h"
)

add_library(csp ${CSP_SOURCES})

target_include_directories(csp
        PUBLIC "include" "${CMAKE_CURRENT_BINARY_DIR}/include"  # this is where the generated config header is placed
        PRIVATE "src"
)

if(ESP_PLATFORM)
    target_link_libraries(csp idf::freertos)
elseif(CSP_POSIX OR CSP_MACOS)
    target_link_libraries(csp pthread)
endif()
