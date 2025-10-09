#!/usr/bin/python3
# coding:utf-8
import os
import re
import pymysql
import time
import paho.mqtt.client as mqtt
import signal
import sys
import json
import socket

class DualStream:
    """Custom stream to redirect output to both console and log file."""
    def __init__(self, filename):
        # self.terminal = sys.stdout  # Standard terminal output (console)
        self.log = open(filename, "w")  # Log file where output will be written
    
    def write(self, message):
        # self.terminal.write(message)  # Print to console
        self.log.write(message)  # Write to log file
    
    def flush(self):
        # self.terminal.flush()  # Ensure the console is flushed
        self.log.flush()  # Ensure the log file is flushed

def redirect_stdout():
    """Redirect standard output to both console and log file."""
    sys.stdout = DualStream("/var/log/mqtt_app.log")  # Change the log file path as needed

def debug_log(message):
    """Helper function to log debug messages, keeping only the latest log."""
    log_file = "/var/log/mqtt_app.log"  # Change the path if needed
    with open(log_file, "w") as f:  # 'w' mode overwrites the file
        f.write(f"{message}\n")
    print(f"[DEBUG] {message}")


# Function to fetch parameters from the database
def fetch_parameters():
    """Fetch MQTT parameters and allowed IPs from the database."""
    connection = None
    mqtt_sub_conf = {}
    sub_allowed_ip = []

    try:
        # Connect to the database
        # debug_log("Connecting to the database...")
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        # debug_log("Connected to the database.")
        
        with connection.cursor(pymysql.cursors.DictCursor) as cursor:
            # Fetch MQTT configuration from the 'mqtt_sub_conf' table
            # debug_log("Fetching parameters from 'mqtt_sub_conf' table...")
            cursor.execute('SELECT * FROM mqtt_sub_conf LIMIT 1;')
            row = cursor.fetchone()
            if row:
                mqtt_sub_conf = row
            
            # Fetch allowed IP addresses from the 'sub_allowed_ip' table
            # debug_log("Fetching allowed IPs from 'sub_allowed_ip' table...")
            cursor.execute('SELECT ip FROM sub_allowed_ip;')
            sub_allowed_ip = [row['ip'] for row in cursor.fetchall()]
        
    except pymysql.MySQLError as e:
        pass
        # debug_log(f"Error fetching data from the database: {e}")
    finally:
        if connection:
            connection.close()
            # debug_log("Database connection closed.")
    
    return mqtt_sub_conf, sub_allowed_ip

def set_analog_input_data_log(ai_data, source):
    """
    Log analog input changes to MySQL if value differs from database.
    
    Note:
    - `ai_data` is 0-based indexed: ai_data[0] → AO1
    - `analog_output.id` in the database is 1-based indexed: id=1 → AO1
    """
    connection = None

    try:
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )

        with connection.cursor() as cursor:
            # Step 1: Fetch current values from the database
            cursor.execute("SELECT id, set_value FROM analog_output ORDER BY id ASC LIMIT 4;")
            rows = cursor.fetchall()

            # Step 2: Store current DB values indexed by 1-based ID
            db_values = {row[0]: float(row[1]) for row in rows}
            
            # Step 3: Compare new ai_data values and update if changed
            for i, new_value in enumerate(ai_data):
                if new_value is None:
                    continue
                    
                db_index = i + 1  # Convert 0-based ai_data index to 1-based DB id
                db_value = db_values.get(db_index)
                if db_value is None or abs(db_value - new_value) > 0.001:
                    # Log and update only if changed
                    log_text = f"AO{db_index} is set value: {new_value:.3f} by {source} via MQTT"
                    cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                    cursor.execute("UPDATE analog_output SET set_value = %s WHERE id = %s;", (new_value, db_index))
                else:
                    print(f"[DEBUG] AO{db_index} unchanged (DB: {db_value}, New: {new_value})")
            # Step 4: Keep only the latest 150 log entries
            cursor.execute("""
                DELETE FROM event_log 
                WHERE id NOT IN (
                    SELECT id FROM (
                        SELECT id FROM event_log ORDER BY id DESC LIMIT 150
                    ) AS temp
                );
            """)

            connection.commit()

    except pymysql.MySQLError as e:
        print(f"[MySQL ERROR] {e}")

    finally:
        if connection:
            connection.close()

"""
# Function to update the MQTT connection status in the database
def update_connection_status(status):
    \"\"\"Update the connection status in the mqtt_sub_conf table.\"\"\"
    connection = None
    try:
        # Connect to the database
        # debug_log(f"Updating connection status to {status}...")
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        
        with connection.cursor() as cursor:
            # Update the connection status
            sql = "UPDATE mqtt_sub_conf SET connection = %s;"
            cursor.execute(sql, (status,))
            connection.commit()  # Commit the transaction
            # debug_log("Database updated successfully.")
    
    except pymysql.MySQLError as e:
        pass
        # debug_log(f"Error updating connection status: {e}")
    
    finally:
        if connection:
            connection.close()
            # debug_log("Database connection closed.")
"""
            
# MQTT Callback when client connects to the broker
def on_connect(client, userdata, flags, rc):
    # debug_log(f"MQTT on_connect called with rc={rc}")
    if rc == 0:
        debug_log("Connected to MQTT Broker!")
        # update_connection_status(1)  # Update status to connected
        client.subscribe(MQTT_TOPIC, qos=MQTT_QOS)  # Subscribe to the topic
    else:
        debug_log(f"Connection failed with code {rc}")
        
# MQTT Callback when client disconnects
def on_disconnect(client, userdata, rc):
    # debug_log("Disconnected from MQTT Broker")
    # update_connection_status(0)  # Update status to disconnected
    if rc == 5:
        debug_log("Not authorized.")  
    elif rc != 0:
        debug_log("Unexpected disconnection, please check configuration. Reconnecting in 5 seconds...")
        # Retry forever if reconnect fails
        while True:
            try:
                # Attempt to reconnect
                result = client.reconnect()
                # debug_log("Reconnected to the MQTT Broker successfully.")
                if result == 0:
                    # debug_log("Reconnected to the MQTT Broker successfully.")
                    break  # Exit loop when reconnection is successful
                else:
                    debug_log(f"[ERROR] Reconnection attempt returned: {result}")
                
                break  # Exit the loop if reconnect is successful
            except Exception as e:
                debug_log(f"[ERROR] Reconnection failed: {e}")
                print("Reconnection failed. Retrying in 5 seconds...")
            time.sleep(5)  # Wait 5 seconds before retrying        

# Function to get local IP address
def get_local_ip(client):
    """Get the local IP address from the MQTT client."""
    try:
        ip = client._sock.getsockname()[0]
        # debug_log(f"Local IP address: {ip}")
        return ip
    except Exception as e:
        # debug_log(f"Error getting local IP: {e}")
        return None

# Parse JSON message format
def parse_json(msg):
    """Parse JSON format messages and return destination, source, and ai_data."""
    try:
        msg_json = json.loads(msg)
        destination = msg_json.get("destination", [])
        source = msg_json.get("source", "")
        ai_data = [None] * 4

        # Parse input data from the JSON message
        for key, value in msg_json.items():
            if key.startswith("AI"):
                index = int(key[2:]) - 1  # Extract the number from "AI1", "AI2", ...
                if 0 <= index < 4:
                    ai_data[index] = float(value)

        return destination, source, ai_data
    except json.JSONDecodeError as e:
        debug_log(f"Error parsing JSON message: {e}")
        return None, None, [None] * 4

# Parse plain text message format
def parse_plain_text(msg):
    """Parse plain text messages with or without newlines and return destination, source, and ai_data."""
    destination, source = None, None
    ai_data = [None] * 4  # Default ai_data with None

    # Normalize AI: Replace newlines with spaces for consistent splitting
    msg = msg.replace("\n", " ")

    # Use regex to extract key-value pairs, allowing flexible spaces after keys
    destination_match = re.search(r"destination:\s*([\d.,\s]+)", msg, re.IGNORECASE)
    source_match = re.search(r"source:\s*([\d.]+)", msg, re.IGNORECASE)
    input_matches = re.findall(r"INPUT\s*(\d+):\s*(\d+)", msg, re.IGNORECASE)

    # Extract destination and source
    if destination_match:
        destination = [ip.strip() for ip in destination_match.group(1).split(",")]
    if source_match:
        source = source_match.group(1).strip()

    # Parse AI values
    for index_str, value_str in input_matches:
        index = int(index_str) - 1  # Convert to 0-based index
        if 0 <= index < 4:
            ai_data[index] = float(value_str)

    return destination, source, ai_data


# MQTT message callback
# MQTT message callback
def on_message(client, userdata, msg):
    """Handle incoming MQTT messages and trigger GPIO control."""
    try:
        msg_str = msg.payload.decode()
        # debug_log(f"Received MQTT message on topic '{msg.topic}': {msg_str}")  # <-- Added debug message
        
        if msg_str.startswith('{'):
            destination, source, ai_data = parse_json(msg_str)
        else:
            destination, source, ai_data = parse_plain_text(msg_str)
        
        # debug_log(f"Parsed message - Source: {source}, Destination: {destination}, AI Data: {ai_data}")  # <-- Debug info

        # Get the local IP dynamically from the MQTT client
        local_ip = get_local_ip(client)
        if local_ip is None:
            # debug_log("Unable to retrieve local IP. Ignoring message.")
            return
        
        # Get sub_allowed_ip from the client object
        sub_allowed_ip = getattr(client, "sub_allowed_ip", [])

        # Check if local IP is in destination and source is in allowed IPs
        if local_ip in destination and source in sub_allowed_ip:
            debug_log("Source and destination validated. Logging analog data...")
            set_analog_input_data_log(ai_data, source)
        else:
            debug_log("Received and ignored MQTT message: Source or destination mismatch.")
    except Exception as e:
        debug_log(f"Error processing MQTT message: {e}")

        
# Initialize MQTT client and callbacks
def mqtt_main():
    """Initialize and run the MQTT client."""
    redirect_stdout()  # Start redirecting stdout to the log file
    mqtt_sub_conf, sub_allowed_ip = fetch_parameters()
    
    # print(f"MQTT Configuration: {mqtt_sub_conf}")  # Print MQTT configuration
    # print(f"Allowed IPs: {sub_allowed_ip}")  # Print allowed IPs for subscription

    if not mqtt_sub_conf:
        # print("No MQTT configuration found.")
        return
        
    if mqtt_sub_conf.get("enable") != 1:
        debug_log("MQTT client is disabled in configuration.")    
        return;     # Exit if "enable" is set
    
    global MQTT_HOST, MQTT_PORT, MQTT_TOPIC, MQTT_QOS
    MQTT_HOST = mqtt_sub_conf.get("broker", "localhost")
    MQTT_PORT = mqtt_sub_conf.get("port", 1883)
    MQTT_TOPIC = mqtt_sub_conf.get("topic", "mqtt_topic")
    MQTT_QOS = int(mqtt_sub_conf.get("qos", 1))
    MQTT_CLIENT_ID = mqtt_sub_conf.get("client_id", "rlhrelay");
    MQTT_LOGIN = mqtt_sub_conf.get("login", 0);
    MQTT_USERNAME = mqtt_sub_conf.get("username", "");
    MQTT_PASSWORD = mqtt_sub_conf.get("password", "");
    
    # TLS parameters
    MQTT_TLS_ENABLE = mqtt_sub_conf.get("tls", 0)  # 1 to enable TLS
    MQTT_TLS_CA = "/etc/ssl/mqtt/certs/ca.crt"
    MQTT_TLS_CERT = "/etc/ssl/mqtt/certs/client.crt"
    MQTT_TLS_KEY = "/etc/ssl/mqtt/certs/client.key"

    # Create MQTT client
    client = mqtt.Client(MQTT_CLIENT_ID)
    
     # Set login credentials if available
    if MQTT_LOGIN == 1:
        if MQTT_USERNAME and MQTT_PASSWORD:
            debug_log(f"Using authentication: {MQTT_USERNAME}")
            client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)
        else:
            debug_log("[WARNING] Login enabled but no username/password provided!")
            
            
    # Enable TLS if configured
    if MQTT_TLS_ENABLE == 1:
        if os.path.exists(MQTT_TLS_CA):
            debug_log(f"Enabling TLS using CA: {MQTT_TLS_CA}")
            client.tls_set(ca_certs=MQTT_TLS_CA)
        else:
            debug_log(f"[ERROR] TLS is enabled but CA file '{MQTT_TLS_CA}' not found!")
            return            
    
    # Store sub_allowed_ip in the client object
    client.sub_allowed_ip = sub_allowed_ip
    
    # Set callback functions
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    client.on_message = on_message

    # Set auto-reconnect and other configurations
    client.reconnect_delay_set(min_delay=1, max_delay=120)
    

    # Run indefinitely and attempt reconnects
    while True:
        try:
            # Attempt to connect to the MQTT broker
            debug_log(f"Attempting to connect to broker at {MQTT_HOST}:{MQTT_PORT}")
            client.connect(MQTT_HOST, MQTT_PORT, 60)
            # After successful connection, break out of the loop
            debug_log("Connected to the broker successfully.")
            break

        except Exception as e:
            debug_log(f"[ERROR] Connection failed: {e}")
            # debug_log("Connection failed. Retrying in 5 seconds...")
        time.sleep(5)  # Wait 5 seconds before retrying
        
    client.loop_start()    
            
    # Now that the client is connected, run indefinitely
    while True:
        time.sleep(1)

if __name__ == "__main__":
    # Run the MQTT client
    mqtt_main()
