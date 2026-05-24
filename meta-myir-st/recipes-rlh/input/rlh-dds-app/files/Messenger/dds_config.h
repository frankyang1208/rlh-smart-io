#ifndef DDS_CONFIG_H
#define DDS_CONFIG_H

#include <string>

#define MAX_OUTPUT_PORT 12
// Add this structure definition BEFORE init_security_config declaration
struct SecurityConfig
{
    bool enable;
    int secure_port_start;
    std::string auth_ca_file;
    std::string id_cert_file;
    std::string id_key_file;
    std::string perm_ca_file;
    std::string governance_file;
    std::string permissions_file;
};

struct DDSConfig
{
    int id;
    bool enable;
    int domain_id;
    std::string topic;
    //std::string data_type;
    //std::string reliability;
    //std::string durability;
    //int deadline; // milliseconds
    std::string sub_participant;
    std::string transport; // RTPS_UDP only
    int control[MAX_OUTPUT_PORT];
    int mapping_protocol[MAX_OUTPUT_PORT];
    std::string mapping_device[MAX_OUTPUT_PORT];
    int selected_input[MAX_OUTPUT_PORT];
    // int retain[MAX_OUTPUT_PORT];
    SecurityConfig security;  // ADD THIS LINE
};

#endif