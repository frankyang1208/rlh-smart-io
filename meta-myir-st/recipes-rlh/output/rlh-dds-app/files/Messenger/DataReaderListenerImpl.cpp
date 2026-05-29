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
#include "config_shared.h"

// Comment out ACE_DEBUG - uncomment the following line to disable
#ifdef ACE_DEBUG
#undef ACE_DEBUG
#endif
#define ACE_DEBUG(x) ((void)0)

void
DataReaderListenerImpl::on_requested_deadline_missed(
  DDS::DataReader_ptr /*reader*/,
  const DDS::RequestedDeadlineMissedStatus& /*status*/)
{
}

void
DataReaderListenerImpl::on_requested_incompatible_qos(
  DDS::DataReader_ptr /*reader*/,
  const DDS::RequestedIncompatibleQosStatus& /*status*/)
{
}

void
DataReaderListenerImpl::on_sample_rejected(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SampleRejectedStatus& /*status*/)
{
}

void
DataReaderListenerImpl::on_liveliness_changed(
  DDS::DataReader_ptr /*reader*/,
  const DDS::LivelinessChangedStatus& /*status*/)
{
}

// Simple JSON validation
bool isValidJSON(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return false;
    
    size_t end = str.find_last_not_of(" \t\n\r");
    std::string trimmed = str.substr(start, end - start + 1);
    
    if ((trimmed[0] == '{' && trimmed[trimmed.length() - 1] == '}') ||
        (trimmed[0] == '[' && trimmed[trimmed.length() - 1] == ']')) {
        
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
                
                if (brace_count < 0 || bracket_count < 0) return false;
            }
        }
        
        return (brace_count == 0 && bracket_count == 0);
    }
    
    return false;
}

// Simple JSON string value extractor
std::string extractJsonStringValue(const std::string& json, const std::string& key) {
    if (!isValidJSON(json)) return "";
    
    std::string search_pattern = "\"" + key + "\"\\s*:\\s*\"";
    size_t pos = json.find(search_pattern);
    if (pos == std::string::npos) return "";
    
    pos += search_pattern.length();
    size_t end_pos = json.find("\"", pos);
    if (end_pos == std::string::npos) return "";
    
    return json.substr(pos, end_pos - pos);
}

// Maximum payload size: 1 KB
#define MAX_PAYLOAD_SIZE 1024

// Save incoming message to database
bool saveIncomingMessageToDB(const std::string& protocol, const std::string& payload) {
    
    // Reject payloads that are too large
    if (payload.length() > MAX_PAYLOAD_SIZE) {
        ACE_ERROR((LM_ERROR, "Payload too large (%zu bytes), max is %d bytes. Rejecting.\n", 
                   payload.length(), MAX_PAYLOAD_SIZE));
        return false;
    }
    
    MYSQL *conn = mysql_init(nullptr);
    if (!conn) {
        ACE_ERROR((LM_ERROR, "mysql_init() failed\n"));
        return false;
    }

    if (!mysql_real_connect(conn, "localhost", "root", "rlh@admin", "smart_db", 3306, nullptr, 0)) {
        ACE_ERROR((LM_ERROR, "mysql_real_connect() failed: %s\n", mysql_error(conn)));
        mysql_close(conn);
        return false;
    }

    char* escaped_payload = new char[payload.length() * 2 + 1];
    mysql_real_escape_string(conn, escaped_payload, payload.c_str(), payload.length());
    
    std::string check_query = "SELECT id FROM cle_incoming_messages WHERE protocol = '" + 
                              protocol + "' AND payload = '" + escaped_payload + "'";
    
    bool exists = false;
    unsigned long existing_id = 0;
    
    if (mysql_query(conn, check_query.c_str())) {
        ACE_ERROR((LM_ERROR, "Failed to check existing message: %s\n", mysql_error(conn)));
        delete[] escaped_payload;
        mysql_close(conn);
        return false;
    }
    
    MYSQL_RES *result = mysql_store_result(conn);
    if (result) {
        if (mysql_num_rows(result) > 0) {
            exists = true;
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row && row[0]) {
                existing_id = strtoul(row[0], NULL, 10);
            }
        }
        mysql_free_result(result);
    }
    
    if (exists) {
        std::string update_query = "UPDATE cle_incoming_messages SET received_at = NOW() WHERE id = " + 
                                   std::to_string(existing_id);
        mysql_query(conn, update_query.c_str());
    } else {
        std::string insert_query = "INSERT INTO cle_incoming_messages (protocol, payload, processed, received_at) "
                                   "VALUES ('" + protocol + "', '" + escaped_payload + "', 0, NOW())";
        mysql_query(conn, insert_query.c_str());
        
        std::string delete_old_query = 
            "DELETE FROM cle_incoming_messages "
            "WHERE id NOT IN ("
            "  SELECT id FROM ("
            "    SELECT id FROM cle_incoming_messages "
            "    ORDER BY received_at DESC "
            "    LIMIT 30"
            "  ) AS temp"
            ")";
        mysql_query(conn, delete_old_query.c_str());
    }
    
    delete[] escaped_payload;
    mysql_close(conn);
    return true;
}

void DataReaderListenerImpl::on_data_available(DDS::DataReader_ptr reader)
{
    Messenger::MessageDataReader_var reader_i =
        Messenger::MessageDataReader::_narrow(reader);

    if (!reader_i)
    {
        ACE_ERROR((LM_ERROR, "ERROR: narrow failed in listener\n"));
        return;
    }

    Messenger::Message message;
    DDS::SampleInfo info;
    
    const DDS::ReturnCode_t error = reader_i->take_next_sample(message, info);
    if (error == DDS::RETCODE_OK) {
        if (!info.valid_data)
            return;
        
        std::string json_text = message.text.in();

        ACE_DEBUG((LM_DEBUG, "\n[DDS] Received JSON: %s\n", json_text.c_str()));
        
        // Save to database
        if (isValidJSON(json_text)) {
            saveIncomingMessageToDB("dds", json_text);
        }
         
        // Check if it's a GPIO control message (has mask and status)
        if (isValidJSON(json_text) && 
            json_text.find("\"from\"") != std::string::npos &&
            json_text.find("\"mask\"") != std::string::npos &&             
            json_text.find("\"status\"") != std::string::npos) {
            
            // Extract the three fields from JSON
            std::string from = extractJsonStringValue(json_text, "from");
            std::string status_bin = extractJsonStringValue(json_text, "status");
            std::string mask_bin = extractJsonStringValue(json_text, "mask");
            if (!from.empty() && !mask_bin.empty() && !status_bin.empty()) {
                std::string combined_text = status_bin + "|" + mask_bin;
                parseIncomingMessage(from, combined_text, g_config);
            }
        }
        
        
    } else {
        ACE_ERROR((LM_ERROR,
                 ACE_TEXT("ERROR: %N:%l: on_data_available() -")
                 ACE_TEXT(" take_next_sample failed!\n")));
    }
}


//void
//DataReaderListenerImpl::on_data_available(DDS::DataReader_ptr reader)
//{
//  Messenger::MessageDataReader_var reader_i =
//    Messenger::MessageDataReader::_narrow(reader);
//
//  if (!reader_i) {
//    ACE_ERROR((LM_ERROR,
//               ACE_TEXT("ERROR: %N:%l: on_data_available() -")
//               ACE_TEXT(" _narrow failed!\n")));
//    ACE_OS::exit(1);
//  }
//
//  Messenger::Message message;
//  DDS::SampleInfo info;
//
//  const DDS::ReturnCode_t error = reader_i->take_next_sample(message, info);
//
//  if (error == DDS::RETCODE_OK) {
//    std::cout << "SampleInfo.sample_rank = " << info.sample_rank << std::endl;
//    std::cout << "SampleInfo.instance_state = " << OpenDDS::DCPS::InstanceState::instance_state_mask_string(info.instance_state) << std::endl;
//
//    if (info.valid_data) {
//      std::cout << "Message: subject    = " << message.subject.in() << std::endl
//                << "         subject_id = " << message.subject_id   << std::endl
//                << "         from       = " << message.from.in()    << std::endl
//                << "         count      = " << message.count        << std::endl
//                << "         text       = " << message.text.in()    << std::endl;
//
//    }
//
//  } else {
//    ACE_ERROR((LM_ERROR,
//               ACE_TEXT("ERROR: %N:%l: on_data_available() -")
//               ACE_TEXT(" take_next_sample failed!\n")));
//  }
//}

void
DataReaderListenerImpl::on_subscription_matched(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SubscriptionMatchedStatus& /*status*/)
{
}

void
DataReaderListenerImpl::on_sample_lost(
  DDS::DataReader_ptr /*reader*/,
  const DDS::SampleLostStatus& /*status*/)
{
}
