#!/usr/bin/python3
# coding:utf-8
import os
import pymysql
import time
import paho.mqtt.client as mqtt
import sys
import json
import socket 

class DualStream:
    """Custom stream to redirect output to both console and log file."""
    def __init__(self, filename):
        self.log = open(filename, "w")  # Log file where output will be written
    
    def write(self, message):
        self.log.write(message)  # Write to log file
    
    def flush(self):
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
    mqtt_pub_conf = {}
    pub_allowed_ip = []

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
            # Fetch MQTT configuration from the 'mqtt_pub_conf' table
            # debug_log("Fetching parameters from 'mqtt_pub_conf' table...")
            cursor.execute('SELECT * FROM mqtt_pub_conf LIMIT 1;')
            row = cursor.fetchone()
            if row:
                mqtt_pub_conf = row
            
            # Fetch allowed IP addresses from the 'pub_allowed_ip' table
            # debug_log("Fetching allowed IPs from 'pub_allowed_ip' table...")
            cursor.execute('SELECT ip FROM pub_allowed_ip;')
            pub_allowed_ip = [row['ip'] for row in cursor.fetchall()]
        
    except pymysql.MySQLError as e:
        debug_log(f"Error fetching data from the database: {e}")
    finally:
        if connection:
            connection.close()
            # debug_log("Database connection closed.")
    
    return mqtt_pub_conf, pub_allowed_ip
    
def format_ain_value(value):
    """
    Format a float value as '00.000' string with zero-padded integer part.
    Example:
      1.234  -> "01.234"
      12.3   -> "12.300"
    """
    return f"{value:06.3f}"  # 6 chars wide: 2 integer digits + dot + 3 decimals

def fetch_analog_input_values():
    """
    Fetch all rows from the analog_input table and return two separate lists:
    - pair_list: [pair1, pair2, pair3, pair4]
    - value_list: [decimal_value1,decimal_value2,decimal_value3,decimal_value4]
    """
    pair_list = []
    value_list = []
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
            sql = "SELECT pair, decimal_value FROM analog_input"
            cursor.execute(sql)
            results = cursor.fetchall()

            for pair, decimal_value in results:
                pair_list.append(pair)
                value_list.append(decimal_value)

    except pymysql.MySQLError as e:
        debug_log(f"Database error: {e}")

    finally:
        if connection:
            connection.close()

    return pair_list, value_list

    
# Function to update the MQTT connection status in the database
def update_connection_status(status):
    """Update the connection status in the mqtt_pub_conf table."""
    connection = None
    try:
        # Connect to the database
        # :debug_log(f"Updating connection status to {status}...")
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        
        with connection.cursor() as cursor:
            # Update the connection status
            sql = "UPDATE mqtt_pub_conf SET connection = %s;"
            cursor.execute(sql, (status,))
            connection.commit()  # Commit the transaction
            # debug_log("Database updated successfully.")
    
    except pymysql.MySQLError as e:
        debug_log(f"Error updating connection status: {e}")
    
    finally:
        if connection:
            connection.close()            
            # debug_log("Database connection closed.")
            
# MQTT Callback when client connects to the broker
def on_connect(client, userdata, flags, rc):
    debug_log(f"MQTT on_connect called with rc={rc}")
    if rc == 0:
        debug_log("Connected to MQTT Broker!")
        update_connection_status(1)  # Update status to connected
    else:
        debug_log(f"Connection failed with code {rc}")

# MQTT Callback when client disconnects
def on_disconnect(client, userdata, rc):
    # debug_log("Disconnected from MQTT Broker")
    update_connection_status(0)  # Update status to disconnected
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

def generate_mqtt_message(client, pub_allowed_ip, pair_list, value_list, MQTT_MS_TYPE):
    """
    Generate an MQTT message in either JSON or plain text format.

    Parameters:
    - client: MQTT client used to get the local IP.
    - pub_allowed_ip (list): List of allowed IPs to receive the message.
    - pair_list (list): List indicating whether to include each pair (1 = include, 0 = exclude).
    - value_list (list): List of decimal_value associated with each pair. 
    - MQTT_MS_TYPE (int): 1 for plain text, 0 for JSON.

    Returns:
    - str: The generated message in the specified format.
    """
    local_ip = get_local_ip(client) or "Unknown"

    # Construct message with destination and source
    message = {
        "destination": pub_allowed_ip,
        "source": local_ip
    }

    # Add AI values only if pair[i] == 1
    for i, pair in enumerate(pair_list):
        if pair == 1:
            message[f"AI{i+1}"] = format_ain_value(value_list[i])

    # Plain text format
    if MQTT_MS_TYPE == 1:
        msg_str = f"destination:{', '.join(pub_allowed_ip)}\n"
        msg_str += f"source:{local_ip}\n"
        for key in sorted(message.keys()):
            if key.startswith("AI"):
                msg_str += f"{key}:{message[key]}\n"
        return msg_str.strip()

    # JSON format
    else:
        return json.dumps(message, indent=2)

        
def publish_mqtt_message(client, topic, message, MQTT_QOS):
    try:
        client.publish(topic, message, qos=MQTT_QOS)
        # debug_log(f"Published message: {message}")
    except Exception as e:
        debug_log(f"Failed to publish message: {e}")        

       
# Initialize MQTT client and callbacks
def mqtt_main():
    """Initialize and run the MQTT client."""
    redirect_stdout()  # Start redirecting stdout to the log file
    
    mqtt_pub_conf, pub_allowed_ip = fetch_parameters()
    
    print(f"MQTT Configuration: {mqtt_pub_conf}")  # Print MQTT configuration
    print(f"Allowed IPs: {pub_allowed_ip}")  # Print allowed IPs for subscription

    if not mqtt_pub_conf:
        print("No MQTT configuration found.")
        return
        
    if mqtt_pub_conf.get("enable") != 1:
        print("MQTT client is disabled in configuration.")    
        return;     # Exit if "enable" is set
    
    global MQTT_HOST, MQTT_PORT, MQTT_TOPIC, MQTT_QOS
    MQTT_HOST = mqtt_pub_conf.get("broker", "localhost")
    MQTT_PORT = int(mqtt_pub_conf.get("port", 1883))
    MQTT_TOPIC = mqtt_pub_conf.get("topic", "mqtt_topic")
    MQTT_QOS = int(mqtt_pub_conf.get("qos", 1))
    MQTT_CLIENT_ID = mqtt_pub_conf.get("client_id", "rlhrelay");
    MQTT_LOGIN = mqtt_pub_conf.get("login", 0);
    MQTT_USERNAME = mqtt_pub_conf.get("username", "");
    MQTT_PASSWORD = mqtt_pub_conf.get("password", "");
    MQTT_MS_TYPE = mqtt_pub_conf.get("msg", 0);
    
    # TLS parameters
    MQTT_TLS_ENABLE = mqtt_pub_conf.get("tls", 0)  # 1 to enable TLS
    MQTT_TLS_CA = "/etc/ssl/mqtt/certs/ca.crt"
    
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
    # Set callback functions
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect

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
            # debug_log("Retrying connection in 5 seconds...")
        time.sleep(5)  # Wait 5 seconds before retrying
    
    # Start MQTT loop only after connection
    # the MQTT publisher also needs to run client.loop_start(), 
    # but only if it needs to handle background tasks like reconnecting and processing incoming messages 
    # (e.g., acknowledgments for QoS 1 and 2).    
    client.loop_start()  
    
    last_bit_fetch_time = time.time()
    # Now that the client is connected, run indefinitely
    previous_input_value = None

    while True:
        # Fetch analog input data every 500ms
        analog_input_pair, input_value = fetch_analog_input_values()
        # Only publish if input_value has changed
        if input_value != previous_input_value:
            message = generate_mqtt_message(client, pub_allowed_ip, analog_input_pair, input_value, MQTT_MS_TYPE)
            publish_mqtt_message(client, MQTT_TOPIC, message, MQTT_QOS)
            previous_input_value = input_value
    
        # Wait 500ms before next check
        time.sleep(1)

if __name__ == "__main__":
    # Run the MQTT client
    mqtt_main()