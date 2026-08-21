#ifndef CONFIG_SHARED_H
#define CONFIG_SHARED_H

#include "dds_config.h"
#include <string>

// global config
extern DDSConfig g_config;

// function
void parseIncomingMessage(const std::string &from,
                          const std::string &text,
                          const DDSConfig &config);
uint32_t binaryStringToUint32(const std::string &bin);                          

#endif