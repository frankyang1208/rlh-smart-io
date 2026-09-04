/*
 *
 *
 * Distributed under the OpenDDS License.
 * See: http://www.opendds.org/license.html
 */

#include <ace/Log_Msg.h>
#include <ace/OS_NS_stdlib.h>

#include "DataReaderListenerImpl.h"
#include "MessengerTypeSupportC.h"
#include "MessengerTypeSupportImpl.h"

#include <iostream>
#include <mysql/mysql.h>
#include <ctime>
#include <sstream>
#include <regex>   
#include <iomanip>
#include <functional>
#include <set>

#include "nlohmann/json.hpp" 

#include "config_shared.h"

using json = nlohmann::json;

// Comment out ACE_DEBUG - uncomment the following line to disable
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

// Maximum payload size: 1 KB
#define MAX_PAYLOAD_SIZE 1024

// ============ DEDUPLICATION HELPER FUNCTIONS ============

std::string DataReaderListenerImpl::extractSourceFromJSON(const nlohmann::json& json_data) {
    if (json_data.contains("source") && json_data["source"].is_string()) {
        return json_data["source"].get<std::string>();
    }
    return "";  // No source field
}

std::string DataReaderListenerImpl::computeMessageHash(const std::string& identifier, const std::string& payload) {
    // For messages with source: use source + payload (or part of it)
    // For messages without source: use payload only (full or partial)
    std::hash<std::string> hasher;
    size_t hash;
    
    if (!identifier.empty()) {
        // Messages with source: combine source + first 100 chars of payload
        hash = hasher(identifier + payload.substr(0, 100));
    } else {
        // Messages without source: use full payload hash
        // For large payloads, use first 200 chars to save memory
        size_t max_len = std::min(payload.length(), size_t(200));
        hash = hasher(payload.substr(0, max_len));
    }
    
    std::stringstream ss;
    ss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return ss.str();
}

void DataReaderListenerImpl::cleanupCache() {
    time_t now = time(nullptr);
    auto it = message_cache_.begin();
    while (it != message_cache_.end()) {
        if (now - it->second.timestamp > DEDUP_WINDOW_SECONDS) {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Cache cleanup - removing entry for identifier: '%s' (age: %ld seconds)\n",
                       it->second.source.c_str(), now - it->second.timestamp));
            it = message_cache_.erase(it);
        } else {
            ++it;
        }
    }
    
    // If cache is still too large, remove oldest entries
    if (message_cache_.size() > MAX_CACHE_SIZE) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: Cache size (%zu) exceeds limit (%zu), removing oldest entries\n",
                   message_cache_.size(), MAX_CACHE_SIZE));
        auto it = message_cache_.begin();
        size_t remove_count = message_cache_.size() - MAX_CACHE_SIZE;
        for (size_t i = 0; i < remove_count && it != message_cache_.end(); ++i) {
            it = message_cache_.erase(it);
        }
    }
}

bool DataReaderListenerImpl::isDuplicate(const std::string& identifier, const std::string& payload, bool has_source) {
    time_t now = time(nullptr);
    std::string hash = computeMessageHash(identifier, payload);
    
    // Clean up old entries first
    cleanupCache();
    
    // Check if this hash exists in cache
    auto it = message_cache_.find(hash);
    if (it != message_cache_.end()) {
        time_t age = now - it->second.timestamp;
        if (age <= DEDUP_WINDOW_SECONDS) {
            // Check if the source status matches (both have source or both don't)
            if (it->second.has_source == has_source) {
                ACE_DEBUG((LM_DEBUG, "DEBUG: DUPLICATE DETECTED - Identifier: '%s', HasSource: %d, Age: %ld seconds (window: %d seconds)\n",
                           identifier.c_str(), has_source, age, DEDUP_WINDOW_SECONDS));
                return true;
            } else {
                // Same hash but different source status - treat as different message
                ACE_DEBUG((LM_DEBUG, "DEBUG: Hash collision but different source status - treating as new message\n"));
                return false;
            }
        } else {
            // Entry expired, remove it
            ACE_DEBUG((LM_DEBUG, "DEBUG: Cache entry expired for identifier: '%s' (age: %ld seconds)\n",
                       identifier.c_str(), age));
            message_cache_.erase(it);
            return false;
        }
    }
    return false;
}

void DataReaderListenerImpl::addToCache(const std::string& identifier, const std::string& payload, bool has_source) {
    time_t now = time(nullptr);
    std::string hash = computeMessageHash(identifier, payload);
    
    MessageCacheEntry entry;
    entry.source = identifier.empty() ? "unknown_source" : identifier;
    entry.payload_hash = hash;
    entry.timestamp = now;
    entry.has_source = has_source;
    
    message_cache_[hash] = entry;
    ACE_DEBUG((LM_DEBUG, "DEBUG: Added to cache - Identifier: '%s', HasSource: %d, Hash: '%s', Cache size: %zu\n",
               identifier.c_str(), has_source, hash.c_str(), message_cache_.size()));
}


// ============ JSON VALIDATION FUNCTIONS ============

// Simple JSON validation
bool isValidJSON(const std::string& str) {
    ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() called with string length: %zu bytes\n", str.length()));
    
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - string is empty or only whitespace\n"));
        return false;
    }
    
    size_t end = str.find_last_not_of(" \t\n\r");
    std::string trimmed = str.substr(start, end - start + 1);
    ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - trimmed string length: %zu bytes\n", trimmed.length()));
    
    if ((trimmed[0] == '{' && trimmed[trimmed.length() - 1] == '}') ||
        (trimmed[0] == '[' && trimmed[trimmed.length() - 1] == ']')) {
        
        ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - valid JSON structure detected (object or array)\n"));
        
        int brace_count = 0;
        int bracket_count = 0;
        bool in_string = false;
        bool escape = false;
        
        for (size_t i = 0; i < trimmed.length(); i++) {
            char c = trimmed[i];
            
            if (escape) {
                escape = false;
                continue;
            }
            
            if (c == '\\') {
                escape = true;
                continue;
            }
            
            if (c == '"' && !escape) {
                in_string = !in_string;
                continue;
            }
            
            if (!in_string) {
                if (c == '{') brace_count++;
                else if (c == '}') brace_count--;
                else if (c == '[') bracket_count++;
                else if (c == ']') bracket_count--;
                
                if (brace_count < 0 || bracket_count < 0) {
                    ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - invalid bracket/brace count\n"));
                    return false;
                }
            }
        }
        
        bool result = (brace_count == 0 && bracket_count == 0);
        ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - validation result: %s\n", result ? "PASSED" : "FAILED"));
        return result;
    }
    
    ACE_DEBUG((LM_DEBUG, "DEBUG: isValidJSON() - not a JSON object or array\n"));
    return false;
}

// Simple JSON string value extractor
std::string extractJsonStringValue(const std::string& json, const std::string& key) {
    ACE_DEBUG((LM_DEBUG, "DEBUG: extractJsonStringValue() called for key: '%s'\n", key.c_str()));
    
    if (!isValidJSON(json)) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: extractJsonStringValue() - invalid JSON provided\n"));
        return "";
    }
    
    std::string search_pattern = "\"" + key + "\"\\s*:\\s*\"";
    size_t pos = json.find(search_pattern);
    if (pos == std::string::npos) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: extractJsonStringValue() - key '%s' not found in JSON\n", key.c_str()));
        return "";
    }
    
    pos += search_pattern.length();
    size_t end_pos = json.find("\"", pos);
    if (end_pos == std::string::npos) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: extractJsonStringValue() - could not find closing quote for key '%s'\n", key.c_str()));
        return "";
    }
    
    std::string value = json.substr(pos, end_pos - pos);
    ACE_DEBUG((LM_DEBUG, "DEBUG: extractJsonStringValue() - extracted value: '%s'\n", value.c_str()));
    return value;
}

void
DataReaderListenerImpl::on_requested_deadline_missed(
  DDS::DataReader_ptr /*reader*/,
  const DDS::RequestedDeadlineMissedStatus& /*status*/)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_requested_deadline_missed() called\n"));
}

void
DataReaderListenerImpl::on_requested_incompatible_qos(
  DDS::DataReader_ptr /*reader*/,
  const DDS::RequestedIncompatibleQosStatus& /*status*/)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_requested_incompatible_qos() called\n"));
}

void
DataReaderListenerImpl::on_sample_rejected(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SampleRejectedStatus& /*status*/)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_sample_rejected() called\n"));
}

void
DataReaderListenerImpl::on_liveliness_changed(
  DDS::DataReader_ptr /*reader*/,
  const DDS::LivelinessChangedStatus& /*status*/)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_liveliness_changed() called\n"));
}

// ============ DATABASE FUNCTIONS ============

// Save incoming message to database
bool saveIncomingMessageToDB(const std::string& protocol, const std::string& payload) {
    ACE_DEBUG((LM_DEBUG, "DEBUG: saveIncomingMessageToDB() called for protocol: '%s', payload length: %zu bytes\n", 
               protocol.c_str(), payload.length()));
    
    // Reject payloads that are too large
    if (payload.length() > MAX_PAYLOAD_SIZE) {
        ACE_ERROR((LM_ERROR, "ERROR: Payload too large (%zu bytes), max is %d bytes. Rejecting.\n", 
                   payload.length(), MAX_PAYLOAD_SIZE));
        return false;
    }
    
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "ERROR: mysql_init() failed\n"));
        return false;
    }
    ACE_DEBUG((LM_DEBUG, "DEBUG: MySQL connection handle created\n"));

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "ERROR: mysql_real_connect() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }
    ACE_DEBUG((LM_DEBUG, "DEBUG: Successfully connected to MySQL database 'smart_db'\n"));

    char* escaped_payload = new char[payload.length() * 2 + 1];
    mysql_real_escape_string(conn, escaped_payload, payload.c_str(), payload.length());
    ACE_DEBUG((LM_DEBUG, "DEBUG: Payload escaped, length: %zu bytes\n", strlen(escaped_payload)));
    
    std::string check_query = "SELECT id FROM cle_incoming_messages WHERE protocol = '" + 
                              protocol + "' AND payload = '" + escaped_payload + "'";
    ACE_DEBUG((LM_DEBUG, "DEBUG: Checking for existing message with query: %s\n", check_query.c_str()));
    
    bool exists = false;
    unsigned long existing_id = 0;
    
    if (mysql_query(conn, check_query.c_str())) {
        ACE_ERROR((LM_ERROR, "ERROR: Failed to check existing message: %s\n", mysql_error(conn)));
        delete[] escaped_payload;
        mysql_close(conn);
        return false;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (result) {
        int num_rows = mysql_num_rows(result);
        ACE_DEBUG((LM_DEBUG, "DEBUG: Query returned %d existing records\n", num_rows));
        
        if (num_rows > 0) {
            exists = true;
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row && row[0]) {
                existing_id = strtoul(row[0], NULL, 10);
                ACE_DEBUG((LM_DEBUG, "DEBUG: Found existing message with ID: %lu\n", existing_id));
            }
        }
        mysql_free_result(result);
    }
    
    if (exists) {
        std::string update_query = "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = " + 
                                   std::to_string(existing_id);
        ACE_DEBUG((LM_DEBUG, "DEBUG: Updating existing message with query: %s\n", update_query.c_str()));
        
        if (mysql_query(conn, update_query.c_str())) {
            ACE_ERROR((LM_ERROR, "ERROR: Failed to update message: %s\n", mysql_error(conn)));
        } else {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Successfully updated existing message\n"));
        }
    } else {
        std::string insert_query = "INSERT INTO cle_incoming_messages (protocol, payload, processed, received_at) "
                                   "VALUES ('" + protocol + "', '" + escaped_payload + "', 0, NOW())";
        ACE_DEBUG((LM_DEBUG, "DEBUG: Inserting new message with query: %s\n", insert_query.c_str()));
        
        if (mysql_query(conn, insert_query.c_str())) {
            ACE_ERROR((LM_ERROR, "ERROR: Failed to insert message: %s\n", mysql_error(conn)));
        } else {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Successfully inserted new message (affected rows: %llu)\n", 
                       mysql_affected_rows(conn)));
        }
        
        std::string delete_old_query = 
            "DELETE FROM cle_incoming_messages "
            "WHERE id NOT IN ("
            "  SELECT id FROM ("
            "    SELECT id FROM cle_incoming_messages "
            "    ORDER BY received_at DESC "
            "    LIMIT 30"
            "  ) AS temp"
            ")";
        ACE_DEBUG((LM_DEBUG, "DEBUG: Cleaning up old messages (keeping latest 30)\n"));
        
        if (mysql_query(conn, delete_old_query.c_str())) {
            ACE_ERROR((LM_ERROR, "ERROR: Failed to delete old messages: %s\n", mysql_error(conn)));
        } else {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Successfully cleaned up old messages (deleted %llu rows)\n", 
                       mysql_affected_rows(conn)));
        }
    }
    
    delete[] escaped_payload;
    mysql_close(conn);
    ACE_DEBUG((LM_DEBUG, "DEBUG: Database connection closed\n"));
    
    return true;
}

/**
 * @description Callback invoked when new DDS data samples are available.
 *              It reads the incoming JSON message, validates it, stores it
 *              in the database, and processes analog input readings.
 *
 * Expected JSON format for analog readings:
 * @code
 * {
 *   "source": "192.168.1.204",
 *   "AI1": "01.234",
 *   "AI2": "12.345",
 *   "AI3": "03.456",
 *   "AI4": "23.567"
 * }
 * @endcode
 * - "source" : identifier of the originating device.
 * - "AI1".."AI4" : stringified floating‑point values (voltage, current, etc.).
 *
 * The method will:
 * - Parse and validate the JSON using nlohmann::json.
 * - Save the entire JSON payload into the database (deduplicated).
 * - If a "source" field exists, build a combined string of all present AI
 *   fields in the format "AI1=value,AI2=value,..." and pass it to
 *   parseIncomingMessage() along with the source.
 *
 * @param reader DDS DataReader that triggered the callback.
 */
/**
 * @description Callback invoked when new DDS data samples are available.
 *              It reads the incoming JSON message, validates it, stores it
 *              in the database, and processes analog input readings.
 *
 * Expected JSON format for analog readings:
 * @code
 * {
 *   "source": "192.168.1.204",
 *   "AI1": "01.234",
 *   "AI2": "12.345",
 *   "AI3": "03.456",
 *   "AI4": "23.567"
 * }
 * @endcode
 * - "source" : identifier of the originating device (optional).
 * - "AI1".."AI4" : stringified floating‑point values (voltage, current, etc.).
 *
 * The method will:
 * - Parse and validate the JSON using nlohmann::json.
 * - Save the entire JSON payload into the database (deduplicated).
 * - If a "source" field exists, build a combined string of all present AI
 *   fields in the format "AI1=value,AI2=value,..." and pass it to
 *   parseIncomingMessage() along with the source.
 *
 * @param reader DDS DataReader that triggered the callback.
 */
void
DataReaderListenerImpl::on_data_available(DDS::DataReader_ptr reader)
{
    ACE_DEBUG((LM_DEBUG, "\n=== on_data_available() called ===\n"));
    
    Messenger::MessageDataReader_var reader_i =
        Messenger::MessageDataReader::_narrow(reader);

    if (!reader_i)
    {
        ACE_ERROR((LM_ERROR, "ERROR: narrow failed in listener\n"));
        return;
    }
    ACE_DEBUG((LM_DEBUG, "DEBUG: DataReader narrowed successfully\n"));

    Messenger::Message message;
    DDS::SampleInfo info;
    
    const DDS::ReturnCode_t error = reader_i->take_next_sample(message, info);
    ACE_DEBUG((LM_DEBUG, "DEBUG: take_next_sample returned code: %d\n", error));
    
    if (error == DDS::RETCODE_OK) {
        ACE_DEBUG((LM_DEBUG, "DEBUG: Sample taken successfully\n"));
        ACE_DEBUG((LM_DEBUG, "DEBUG: Sample info - valid_data: %d, sample_rank: %d, instance_state: %d\n", 
                   info.valid_data, info.sample_rank, info.instance_state));
        
        if (!info.valid_data) {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Sample has invalid data, skipping processing\n"));
            return;
        }
        
        std::string json_text = message.text.in();
        ACE_DEBUG((LM_DEBUG, "\n[DDS] Received JSON (length: %zu bytes): %s\n", 
                   json_text.length(), json_text.c_str()));
        
        // Use nlohmann/json to parse
        nlohmann::json json_data;
        bool is_valid = false;
        
        try {
            json_data = nlohmann::json::parse(json_text);
            is_valid = true;
            ACE_DEBUG((LM_DEBUG, "DEBUG: JSON parsed successfully\n"));
        } catch (const nlohmann::json::parse_error& e) {
            ACE_DEBUG((LM_DEBUG, "DEBUG: JSON parse error: %s\n", e.what()));
            is_valid = false;
        }
        
        ACE_DEBUG((LM_DEBUG, "DEBUG: JSON validation result: %s\n", is_valid ? "VALID" : "INVALID"));
        
        // ============ DEDUPLICATION CHECK ============
        bool process_message = true;
        std::string identifier;
        bool has_source = false;
        
        if (is_valid) {
            // Extract source if present
            identifier = extractSourceFromJSON(json_data);
            has_source = !identifier.empty();
            
            if (has_source) {
                ACE_DEBUG((LM_DEBUG, "DEBUG: Message has source: '%s'\n", identifier.c_str()));
            } else {
                ACE_DEBUG((LM_DEBUG, "DEBUG: Message has NO source field - using payload-based deduplication\n"));
            }
            
            // Check for duplicates
            if (isDuplicate(identifier, json_text, has_source)) {
                ACE_DEBUG((LM_DEBUG, "DEBUG: DUPLICATE MESSAGE %s - SKIPPING database save and processing\n", 
                           has_source ? ("from source '" + identifier + "'").c_str() : "(no source)"));
                process_message = false;
            } else {
                ACE_DEBUG((LM_DEBUG, "DEBUG: NEW MESSAGE %s - will process\n", 
                           has_source ? ("from source '" + identifier + "'").c_str() : "(no source)"));
                // Add to cache for future deduplication
                addToCache(identifier, json_text, has_source);
            }
        } else {
            // Invalid JSON - still try to deduplicate based on raw text
            ACE_DEBUG((LM_DEBUG, "DEBUG: Invalid JSON - using raw text for deduplication\n"));
            if (isDuplicate("", json_text, false)) {
                ACE_DEBUG((LM_DEBUG, "DEBUG: DUPLICATE invalid JSON - SKIPPING\n"));
                process_message = false;
            } else {
                addToCache("", json_text, false);
            }
        }
        
        // ============ DATABASE SAVE ============
        if (is_valid && process_message) {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Attempting to save message to database...\n"));
            bool db_result = saveIncomingMessageToDB("dds", json_text);
            ACE_DEBUG((LM_DEBUG, "DEBUG: Database save %s\n", db_result ? "SUCCESSFUL" : "FAILED"));
        } else if (!process_message) {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Skipping database save - duplicate message detected\n"));
        } else {
            ACE_DEBUG((LM_DEBUG, "DEBUG: Skipping database save - invalid JSON\n"));
        }
        
        // ============ ANALOG READINGS PROCESSING ============
        // Only process if message is valid, not duplicate, and has source
        if (is_valid && process_message && has_source)
        {
            std::string source = identifier;
            
            // Validate allowed keys only
            static const std::set<std::string> allowed_keys = {"source", "AI1", "AI2", "AI3", "AI4"};
            for (auto& [key, _] : json_data.items())
            {
                if (allowed_keys.find(key) == allowed_keys.end())
                {
                    ACE_DEBUG((LM_DEBUG, "DEBUG: Rejected - extra key '%s' found\n", key.c_str()));
                    return; // or continue to next sample
                }
            }
        
            // Validate AI fields are numeric strings
            const char* ai_keys[] = {"AI1", "AI2", "AI3", "AI4"};
            std::ostringstream combined_stream;
            bool first = true;
            bool any_ai = false;
        
            for (const char* key : ai_keys)
            {
                if (json_data.contains(key))
                {
                    if (!json_data[key].is_string())
                    {
                        ACE_DEBUG((LM_DEBUG, "DEBUG: Rejected - '%s' is not a string\n", key));
                        return;
                    }
                    std::string val = json_data[key].get<std::string>();
                    // Simple regex for a decimal number (e.g., 01.234 or 12.345)
                    std::regex num_pattern(R"(^[0-9]+\.[0-9]+$)");  // adjust as needed
                    if (!std::regex_match(val, num_pattern))
                    {
                        ACE_DEBUG((LM_DEBUG, "DEBUG: Rejected - '%s' value '%s' is not numeric\n",
                                   key, val.c_str()));
                        return;
                    }
                    any_ai = true;
                    if (!first) combined_stream << ",";
                    combined_stream << key << "=" << val;
                    first = false;
                }
            }
        
            // Only process if at least one AI field exists
            if (any_ai)
            {
                std::string combined_text = combined_stream.str();
                ACE_DEBUG((LM_DEBUG, "DEBUG: Calling parseIncomingMessage with combined_text: '%s'\n",
                           combined_text.c_str()));
                parseIncomingMessage(source, combined_text, g_config);
                ACE_DEBUG((LM_DEBUG, "DEBUG: parseIncomingMessage completed\n"));
            }
            else
            {
                ACE_DEBUG((LM_DEBUG, "DEBUG: No AI fields found – ignoring message\n"));
            }
        }
        else
        {
            if (!has_source && is_valid && process_message) {
                ACE_DEBUG((LM_DEBUG, "DEBUG: No 'source' field – skipping analog processing\n"));
            }
        }        
    } else {
        ACE_ERROR((LM_ERROR,
                 ACE_TEXT("ERROR: %N:%l: on_data_available() -")
                 ACE_TEXT(" take_next_sample failed! Error code: %d\n"), error));
    }
    
    ACE_DEBUG((LM_DEBUG, "=== on_data_available() completed ===\n\n"));
}

void
DataReaderListenerImpl::on_subscription_matched(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SubscriptionMatchedStatus& status)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_subscription_matched() called - "
             "current_count: %d, current_count_change: %d, total_count: %d\n",
             status.current_count, status.current_count_change, status.total_count));
}

void
DataReaderListenerImpl::on_sample_lost(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SampleLostStatus& status)
{
  ACE_DEBUG((LM_DEBUG, "DEBUG: on_sample_lost() called - "
             "total_count: %d, total_count_change: %d\n",
             status.total_count, status.total_count_change));
}