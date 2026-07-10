cmake_minimum_required(VERSION 3.0...3.12)
project(opcua_server CXX)

if(${CMAKE_VERSION} VERSION_LESS 3.12)
    cmake_policy(VERSION ${CMAKE_MAJOR_VERSION}.${CMAKE_MINOR_VERSION})
endif()

# Find open62541
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    # Client is built standalone. Find installed open62541
    find_package(open62541 REQUIRED)
endif()

# Find MySQL/MariaDB using find_path/find_library
find_path(MYSQL_INCLUDE_DIR
    NAMES mysql.h
    PATHS
        /usr/include/mysql
        /usr/include/mariadb
        /usr/local/include/mysql
)

find_library(MYSQL_LIBRARY
    NAMES mariadb mysqlclient
    PATHS
        /usr/lib
        /usr/local/lib
)

# Check if MySQL found
if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_LIBRARY)
    message(FATAL_ERROR "MySQL/MariaDB not found. Please install mariadb development package")
endif()

# Optional: Enable debug
option(ENABLE_DEBUG "Enable debug output" OFF)

# Add executable
add_executable(opcua_server opcua_server.cpp)

# Include directories
target_include_directories(opcua_server PRIVATE
    ${MYSQL_INCLUDE_DIR}
)

# Link libraries
target_link_libraries(opcua_server
    open62541::open62541
    ${MYSQL_LIBRARY}
    pthread
    dl
    m
)

# Compiler flags
target_compile_options(opcua_server PRIVATE
    -Wall
    -Wextra
    -O2
)

if(ENABLE_DEBUG)
    target_compile_definitions(opcua_server PRIVATE DEBUG)
    target_compile_options(opcua_server PRIVATE -g -DDEBUG)
endif()

# Set output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)

# Print configuration
message(STATUS "Configuration:")
message(STATUS "  MYSQL_INCLUDE_DIR: ${MYSQL_INCLUDE_DIR}")
message(STATUS "  MYSQL_LIBRARY: ${MYSQL_LIBRARY}")
message(STATUS "  ENABLE_DEBUG: ${ENABLE_DEBUG}")

# Install
install(TARGETS opcua_server
        RUNTIME DESTINATION bin)