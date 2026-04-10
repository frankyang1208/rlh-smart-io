#ifndef DDS_CONFIG_H
#define DDS_CONFIG_H

#include <string>

#define MAX_OUTPUT_PORT 12

struct DDSConfig
{
    int id;
    bool enable;
    int domain_id;
    std::string topic;
    std::string data_type;
    std::string reliability;
    std::string durability;
    int deadline; // milliseconds
    std::string sub_participant;
    std::string transport; // RTPS_UDP only
    int control[MAX_OUTPUT_PORT];
    int mapping_protocol[MAX_OUTPUT_PORT];
    std::string mapping_device[MAX_OUTPUT_PORT];
    int selected_input[MAX_OUTPUT_PORT];
};

#endif