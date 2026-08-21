cmake_minimum_required(VERSION 3.3...4.0)
project(opendds_devguide_messenger CXX)

enable_testing()

find_package(OpenDDS REQUIRED)
include(opendds_testing)

# ------------------------------------------------------------
# Find nlohmann-json
# ------------------------------------------------------------
find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    # If not found via package, try to find it manually
    find_path(NLOHMANN_INCLUDE_DIR
        NAMES nlohmann/json.hpp json.hpp
        PATHS 
            ${STAGING_INCDIR}
            /usr/include
            /usr/local/include
    )
    
    if(NLOHMANN_INCLUDE_DIR)
        message(STATUS "nlohmann-json found manually at: ${NLOHMANH_INCLUDE_DIR}")
        set(NLOHMANN_INCLUDE_DIRS ${NLOHMANN_INCLUDE_DIR})
    else()
        message(FATAL_ERROR "nlohmann-json not found! Please install nlohmann-json")
    endif()
else()
    message(STATUS "nlohmann-json found via find_package")
endif()

# ------------------------------------------------------------
# IDL TypeSupport Library
# ------------------------------------------------------------
add_library(messenger_idl)
opendds_target_sources(messenger_idl PUBLIC "Messenger.idl")

target_link_libraries(messenger_idl PUBLIC OpenDDS::Dcps)

# ------------------------------------------------------------
# OpenDDS libraries (base set)
# ------------------------------------------------------------
set(opendds_libs
  OpenDDS::Dcps
  OpenDDS::InfoRepoDiscovery
  OpenDDS::Tcp
  OpenDDS::Rtps
  OpenDDS::Rtps_Udp
  messenger_idl
)

# ------------------------------------------------------------
# Check for DDS Security support
# ------------------------------------------------------------
set(OPEN_DDS_SECURITY_ENABLED FALSE)

if (TARGET OpenDDS::Security OR EXISTS "${OpenDDS_DIR}/lib/libOpenDDS_Security.so")
    message(STATUS "OpenDDS Security: ENABLED")
    set(OPEN_DDS_SECURITY_ENABLED TRUE)
    
    # Add only OpenDDS::Security (BuiltInSecurity is not a separate target)
    list(APPEND opendds_libs
        OpenDDS::Security
    )
    
    add_compile_definitions(USE_OPENDDS_SECURITY)
    message(STATUS "Building with OpenDDS Security support (RTPS_SECURE available)")
else()
    message(WARNING "OpenDDS Security: NOT FOUND (building without security support)")
    add_compile_definitions(OPEN_DDS_NO_SECURITY)
endif()

# ------------------------------------------------------------
# Find MySQL client library
# ------------------------------------------------------------
find_library(MYSQL_LIBRARY NAMES mysqlclient mariadbclient)
find_path(MYSQL_INCLUDE_DIR NAMES mysql.h PATHS /usr/include/mysql /usr/include)

if(MYSQL_LIBRARY AND MYSQL_INCLUDE_DIR)
    message(STATUS "MySQL found: ${MYSQL_LIBRARY}")
    set(MYSQL_FOUND TRUE)
else()
    message(WARNING "MySQL not found - will build without MySQL support")
    set(MYSQL_FOUND FALSE)
endif()

# ------------------------------------------------------------
# Common include directory
# ------------------------------------------------------------
set(COMMON_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# ------------------------------------------------------------
# Publisher
# ------------------------------------------------------------
# add_executable(publisher
#   Publisher.cpp
# )

# target_include_directories(publisher PRIVATE
#     ${COMMON_INCLUDE_DIR}
#     ${MYSQL_INCLUDE_DIR}
# )

# target_link_libraries(publisher
#     ${opendds_libs}
#     ${MYSQL_LIBRARY}
# )

# Add OpenSSL and Xerces-C for security if enabled
# if (OPEN_DDS_SECURITY_ENABLED)
#     find_package(OpenSSL REQUIRED)
#     find_package(XercesC REQUIRED)
#     target_link_libraries(publisher
#         OpenSSL::SSL
#         OpenSSL::Crypto
#         XercesC::XercesC
#     )
# endif()

# ------------------------------------------------------------
# Subscriber
# ------------------------------------------------------------
add_executable(subscriber
  Subscriber.cpp
  DataReaderListenerImpl.cpp
)

# Strip the executable after building
add_custom_command(TARGET subscriber POST_BUILD
    COMMAND ${CMAKE_STRIP} $<TARGET_FILE:subscriber>
    COMMENT "Stripping subscriber executable"
    VERBATIM
)

target_include_directories(subscriber PRIVATE
    ${COMMON_INCLUDE_DIR}
    ${MYSQL_INCLUDE_DIR}
)

target_link_libraries(subscriber
    ${opendds_libs}
    ${MYSQL_LIBRARY}
)

# Add OpenSSL and Xerces-C for security if enabled
if (OPEN_DDS_SECURITY_ENABLED)
    target_link_libraries(subscriber
        OpenSSL::SSL
        OpenSSL::Crypto
        XercesC::XercesC
    )
endif()

# ------------------------------------------------------------
# Testing
# ------------------------------------------------------------
# configure_file(rtps.ini . COPYONLY)
# opendds_add_test(NAME info_repo)
# opendds_add_test(NAME rtps ARGS --rtps)

# ------------------------------------------------------------
# Print build configuration summary
# ------------------------------------------------------------
message(STATUS "")
message(STATUS "=== Build Configuration Summary ===")
message(STATUS "OpenDDS Security: ${OPEN_DDS_SECURITY_ENABLED}")
message(STATUS "MySQL Support: ${MYSQL_FOUND}")
message(STATUS "===================================")