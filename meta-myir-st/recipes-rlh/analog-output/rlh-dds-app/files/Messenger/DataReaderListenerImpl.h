/*
 *
 *
 * Distributed under the OpenDDS License.
 * See: http://www.opendds.org/license.html
 */

#ifndef DATAREADER_LISTENER_IMPL_H
#define DATAREADER_LISTENER_IMPL_H

#include <ace/Global_Macros.h>

#include <dds/DdsDcpsSubscriptionC.h>
#include <dds/DCPS/LocalObject.h>
#include <dds/DCPS/Definitions.h>

// Standard library includes - must come before any usage
#include <map>
#include <string>
#include <vector>
#include <ctime>
#include <cstddef>

// Third-party includes
#include <nlohmann/json.hpp>

// Forward declarations
struct Config;
struct DDSConfig;

// Structure for tracking recent messages
struct MessageCacheEntry {
    std::string source;          // "unknown_source" for messages without source
    std::string payload_hash;
    time_t timestamp;
    bool has_source;             // Track if original message had source
    
    // Default constructor
    MessageCacheEntry() : source(""), payload_hash(""), timestamp(0), has_source(false) {}
};

class DataReaderListenerImpl
  : public virtual OpenDDS::DCPS::LocalObject<DDS::DataReaderListener> {
public:
  virtual void on_requested_deadline_missed(
    DDS::DataReader_ptr reader,
    const DDS::RequestedDeadlineMissedStatus& status);

  virtual void on_requested_incompatible_qos(
    DDS::DataReader_ptr reader,
    const DDS::RequestedIncompatibleQosStatus& status);

  virtual void on_sample_rejected(
    DDS::DataReader_ptr reader,
    const DDS::SampleRejectedStatus& status);

  virtual void on_liveliness_changed(
    DDS::DataReader_ptr reader,
    const DDS::LivelinessChangedStatus& status);

  virtual void on_data_available(
    DDS::DataReader_ptr reader);

  virtual void on_subscription_matched(
    DDS::DataReader_ptr reader,
    const DDS::SubscriptionMatchedStatus& status);

  virtual void on_sample_lost(
    DDS::DataReader_ptr reader,
    const DDS::SampleLostStatus& status);
    
private:
    // Cache for deduplication
    std::map<std::string, MessageCacheEntry> message_cache_;
    static const int DEDUP_WINDOW_SECONDS = 5;  // 5 seconds window
    static const size_t MAX_CACHE_SIZE = 100;    // Prevent memory issues
    
    // Helper methods
    std::string computeMessageHash(const std::string& identifier, const std::string& payload);
    bool isDuplicate(const std::string& identifier, const std::string& payload, bool has_source);
    void cleanupCache();
    void addToCache(const std::string& identifier, const std::string& payload, bool has_source);
    std::string extractSourceFromJSON(const nlohmann::json& json_data);    
};

#endif /* DATAREADER_LISTENER_IMPL_H */
