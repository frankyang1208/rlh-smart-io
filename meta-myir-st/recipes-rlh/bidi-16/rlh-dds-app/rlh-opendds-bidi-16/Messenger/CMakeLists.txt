cmake_minimum_required(VERSION 3.3...4.0)
project(opendds_devguide_messenger CXX)

enable_testing()

find_package(OpenDDS REQUIRED)
include(opendds_testing)

# ------------------------------------------------------------
# IDL TypeSupport Library
# ------------------------------------------------------------
add_library(messenger_idl)
opendds_target_sources(messenger_idl PUBLIC "Messenger.idl")

target_link_libraries(messenger_idl PUBLIC OpenDDS::Dcps)

# ------------------------------------------------------------
# OpenDDS libraries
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
# Common include directory (IMPORTANT FIX)
# This makes config_shared.h and dds_config.h visible
# ------------------------------------------------------------
set(COMMON_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# ------------------------------------------------------------
# Publisher
# ------------------------------------------------------------
add_executable(publisher
  Publisher.cpp
)

target_include_directories(publisher PRIVATE
  ${COMMON_INCLUDE_DIR}
)

target_link_libraries(publisher
  ${opendds_libs}
  mysqlclient
)

# ------------------------------------------------------------
# Subscriber
# ------------------------------------------------------------
add_executable(subscriber
  Subscriber.cpp
  DataReaderListenerImpl.cpp
)

target_include_directories(subscriber PRIVATE
  ${COMMON_INCLUDE_DIR}
)

target_link_libraries(subscriber
  ${opendds_libs}
  mysqlclient
)

# ------------------------------------------------------------
# Testing
# ------------------------------------------------------------
configure_file(rtps.ini . COPYONLY)

opendds_add_test(NAME info_repo)
opendds_add_test(NAME rtps ARGS --rtps)