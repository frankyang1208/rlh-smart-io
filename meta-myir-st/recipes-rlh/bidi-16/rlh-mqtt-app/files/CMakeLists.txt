cmake_minimum_required(VERSION 3.10)
project(MQTTBroker)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================================================================
# Options
# ============================================================================

option(BUILD_PUBLISHER "Build MQTT Publisher" ON)
option(BUILD_SUBSCRIBER "Build MQTT Subscriber" ON)
option(ENABLE_DEBUG "Enable debug output" OFF)

# ============================================================================
# Compiler definitions
# ============================================================================

if(ENABLE_DEBUG)
    add_compile_definitions(DEBUG)
    message(STATUS "Debug mode enabled")
endif()

# ============================================================================
# Find packages
# ============================================================================

# MySQL/MariaDB C API (for both publisher and subscriber)
find_path(MYSQL_INCLUDE_DIR
    NAMES mysql.h
    PATHS /usr/include/mysql
)

find_library(MYSQL_LIBRARY
    NAMES mysqlclient mariadb
    PATHS /usr/lib
)

# OpenSSL
find_package(OpenSSL REQUIRED)

# Paho MQTT C++
find_library(PAHO_CXX_LIB
    NAMES paho-mqttpp3
    PATHS /usr/lib
)

find_library(PAHO_C_SSL_LIB
    NAMES paho-mqtt3as
    PATHS /usr/lib
)

# jsoncpp (only for subscriber)
find_library(JSONCPP_LIB
    NAMES jsoncpp
    PATHS /usr/lib
)

# ============================================================================
# Set include directories
# ============================================================================

set(MYSQL_INCLUDE_DIRS ${MYSQL_INCLUDE_DIR})
set(MYSQL_LIBRARIES ${MYSQL_LIBRARY})

# ============================================================================
# nlohmann/json for publisher - use system library if available, otherwise download
# ============================================================================

if(BUILD_PUBLISHER)
    # Try to find system nlohmann/json
    find_path(NLOHMANN_JSON_INCLUDE_DIR
        NAMES nlohmann/json.hpp
        PATHS /usr/include /usr/local/include
    )
    
    if(NLOHMANN_JSON_INCLUDE_DIR)
        message(STATUS "Found system nlohmann/json at ${NLOHMANN_JSON_INCLUDE_DIR}")
        set(NLOHMANN_JSON_INCLUDE_DIRS ${NLOHMANN_JSON_INCLUDE_DIR})
    else()
        message(STATUS "System nlohmann/json not found, downloading...")
        include(FetchContent)
        FetchContent_Declare(
            nlohmann_json
            URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp
        )
        FetchContent_MakeAvailable(nlohmann_json)
        set(NLOHMANN_JSON_INCLUDE_DIRS ${nlohmann_json_SOURCE_DIR})
    endif()
endif()

# ============================================================================
# Build Publisher
# ============================================================================

if(BUILD_PUBLISHER)
    add_executable(mqtt_publisher mqtt_publisher.cpp)
    
    target_include_directories(mqtt_publisher PRIVATE
        ${MYSQL_INCLUDE_DIRS}
        ${NLOHMANN_JSON_INCLUDE_DIRS}
    )
    
    target_link_libraries(mqtt_publisher
        ${PAHO_CXX_LIB}
        ${PAHO_C_SSL_LIB}
        ${MYSQL_LIBRARIES}
        ${OPENSSL_LIBRARIES}
        pthread
    )
    
    target_compile_options(mqtt_publisher PRIVATE -Wall -Wextra -O2)
    
    message(STATUS "Publisher build enabled")
endif()

# ============================================================================
# Build Subscriber (using MySQL C API, not C++ connector)
# ============================================================================

if(BUILD_SUBSCRIBER)
    add_executable(mqtt_subscriber mqtt_subscriber.cpp)
    
    target_include_directories(mqtt_subscriber PRIVATE
        ${MYSQL_INCLUDE_DIRS}
    )
    
    target_link_libraries(mqtt_subscriber
        ${PAHO_CXX_LIB}
        ${PAHO_C_SSL_LIB}
        ${MYSQL_LIBRARIES}
        ${JSONCPP_LIB}
        ${OPENSSL_LIBRARIES}
        pthread
    )
    
    target_compile_options(mqtt_subscriber PRIVATE -Wall -Wextra -O2)
    
    message(STATUS "Subscriber build enabled")
endif()

# ============================================================================
# Print build summary
# ============================================================================

message(STATUS "========================================")
message(STATUS "MQTT Broker Build Configuration")
message(STATUS "========================================")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Publisher: ${BUILD_PUBLISHER}")
message(STATUS "Build Subscriber: ${BUILD_SUBSCRIBER}")
message(STATUS "Debug Mode: ${ENABLE_DEBUG}")
message(STATUS "MySQL Include: ${MYSQL_INCLUDE_DIRS}")
message(STATUS "MySQL Library: ${MYSQL_LIBRARIES}")
message(STATUS "========================================")