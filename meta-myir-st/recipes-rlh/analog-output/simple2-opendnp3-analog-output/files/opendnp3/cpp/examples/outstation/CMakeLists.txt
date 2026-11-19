add_executable(opendnp3-outstation ./outstation_analog_output.cpp)
target_link_libraries (opendnp3-outstation PRIVATE opendnp3 mysqlclient)
set_target_properties(opendnp3-outstation PROPERTIES FOLDER cpp/examples)
install(TARGETS opendnp3-outstation RUNTIME DESTINATION bin)
