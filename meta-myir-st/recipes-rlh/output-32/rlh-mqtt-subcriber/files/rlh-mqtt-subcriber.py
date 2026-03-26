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

MASK_24BIT = 0xFFFFFF

def set_bit(value, bit_position):
    if bit_position < 0 or bit_position >= 24:
        return value
    return (value | (1 << bit_position)) & MASK_24BIT

def clear_bit(value, bit_position):
    if bit_position < 0 or bit_position >= 24:
        return value
    return (value & ~(1 << bit_position)) & MASK_24BIT

def is_bit_set(value, bit_position):
    if bit_position < 0 or bit_position >= 24:
        return 0
    return (value >> bit_position) & 1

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

# Updated deterministic 24-channel GPIO control with edge-triggered logging
def set_gpio_log(input_data, source):
    """
    Control 24 GPIO pins deterministically with edge-triggered logging and fail-safe behavior.

    input_data: list of 24 values (0 or 1)
    source: string identifier for logging
    """
    if len(input_data) != 24:
        debug_log(f"[ERROR] input_data length {len(input_data)} != 24")
        return
        
    #define OUTPUT_1       (116)   //PH4
    #define OUTPUT_2       (135)   //PI7
    #define OUTPUT_3       (50)    //PD2
    #define OUTPUT_4       (40)    //PC8
    #define OUTPUT_5       (60)    //PD12 
    #define OUTPUT_6       (130)   //PI2
    #define OUTPUT_7       (45)    //PC13  
    #define OUTPUT_8       (74)    //PE10 
    #define OUTPUT_9       (72)    //PE8
    #define OUTPUT_10      (128)   //PI0
    #define OUTPUT_11      (108)   //PG12
    #define OUTPUT_12      (59)    //PD11  new added
    #define OUTPUT_13      (77)    //PE13  new added
    #define OUTPUT_14      (103)   //PG7
    #define OUTPUT_15      (62)    //PD14
    #define OUTPUT_16      (63)    //PD15
    #define OUTPUT_17      (64)    //PE0
    #define OUTPUT_18      (49)    //PD1   new added
    #define OUTPUT_19      (111)   //PG15  new added
    #define OUTPUT_20      (58)    //PD10  new added
    #define OUTPUT_21      (79)    //PE15  new added
    #define OUTPUT_22      (15)    //PA15  new added
    #define OUTPUT_23      (81)    //PF1   new added
    #define OUTPUT_24      (52)    //PD4   new added  
    
    #define OUTPUT_1S       "PH4"
    #define OUTPUT_2S       "PI7"
    #define OUTPUT_3S       "PD2"
    #define OUTPUT_4S       "PC8"
    #define OUTPUT_5S       "PD12" 
    #define OUTPUT_6S       "PI2"
    #define OUTPUT_7S       "PC13"  
    #define OUTPUT_8S       "PE10" 
    #define OUTPUT_9S       "PE8"
    #define OUTPUT_10S      "PI0"
    #define OUTPUT_11S      "PG12"
    #define OUTPUT_12S      "PD11"  //  new added
    #define OUTPUT_13S      "PE13"  //  new added
    #define OUTPUT_14S      "PG7"
    #define OUTPUT_15S      "PD14"
    #define OUTPUT_16S      "PD15"
    #define OUTPUT_17S      "PE0"
    #define OUTPUT_18S      "PD1"   // new added
    #define OUTPUT_19S      "PG15"  // new added
    #define OUTPUT_20S      "PD10"  // new added
    #define OUTPUT_21S      "PE15"  // new added
    #define OUTPUT_22S      "PA15"  // new added
    #define OUTPUT_23S      "PF1"   // new added
    #define OUTPUT_24S      "PD4"   // new added          
        
    gpio_pins = ["PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11",
                 "PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11",
                 "PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11"]
    gpio_leds = ["PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12",
                 "PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12",
                 "PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12"]    
    cur_state = [0] * 24  # store current GPIO states

    # Open GPIO files for reading/writing once (deterministic)
    gpio_files = {}
    for i, pin in enumerate(gpio_pins + gpio_leds):
        try:
            gpio_files[pin] = open(f'/sys/class/gpio/{pin}/value', 'r+')
        except Exception as e:
            debug_log(f"[FAIL-SAFE] Cannot open GPIO {pin}: {e}")

    # Read current state
    for i, pin in enumerate(gpio_pins):
        f = gpio_files.get(pin)
        if f:
            f.seek(0)
            try:
                cur_state[i] = int(f.read().strip())
            except Exception as e:
                cur_state[i] = 0
                debug_log(f"[WARN] Reading GPIO {pin} failed: {e}")

    # Apply edge-triggered updates
    for i, new_val in enumerate(input_data):
        if new_val is None:
            continue

        # Update GPIO output only if changed
        pin = gpio_pins[i]
        f = gpio_files.get(pin)
        if f and cur_state[i] != new_val:
            try:
                f.seek(0)
                f.write(str(new_val))
                f.flush()
                cur_state[i] = new_val
            except Exception as e:
                debug_log(f"[FAIL-SAFE] Writing GPIO {pin} failed: {e}")
                cur_state[i] = 0
                try:
                    f.seek(0)
                    f.write('0')
                    f.flush()
                except:
                    pass

    # Update LEDs same way
    for i, new_val in enumerate(input_data):
        if new_val is None:
            continue
        pin = gpio_leds[i]
        f = gpio_files.get(pin)
        if f:
            try:
                f.seek(0)
                f.write(str(new_val))
                f.flush()
            except Exception as e:
                debug_log(f"[WARN] Writing LED {pin} failed: {e}")

    # Close all GPIO files
    for f in gpio_files.values():
        try:
            f.close()
        except:
            pass

    # Edge-triggered logging to database
    try:
        conn = pymysql.connect(
            db='smart_db', user='root', passwd='rlh@admin', host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        with conn.cursor() as cursor:
            for i, val in enumerate(input_data):
                if val is None or cur_state[i] == val:
                    continue
                log_text = f"Triggered Relay {i+1} to {'On' if val else 'Off'} by {source} via MQTT"
                cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                cursor.execute(f"UPDATE output SET status={val} WHERE id={i};")
            # Keep only latest 150 logs
            cursor.execute("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);")
            cursor.execute("UPDATE updated SET status=1;")
            conn.commit()
    except pymysql.MySQLError as e:
        debug_log(f"[DB ERROR] {e}")
    finally:
        if conn:
            conn.close()

# Function to control GPIO pins and log events
#def set_gpio_log(input_data, source):
#    connection = None
#    gpio_pins = ["PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11",
#                 "PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11",
#                 "PE0", "PD15", "PI2", "PC13", "PE10", "PD14", "PG7", "PE11"]
#    gpio_leds = ["PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12",
#                 "PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12",
#                 "PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12"]
#    
#    # Current state of each GPIO pin
#    cur_bit_state = [0] * 24
#
#    # Read the current state of GPIO pins
#    for i, gpio in enumerate(gpio_pins):
#        try:
#            with open(f'/sys/class/gpio/{gpio}/value', 'r') as f:
#                cur_bit_state[i] = int(f.read().strip())
#        except FileNotFoundError:
#            # print(f"GPIO pin {gpio} not found.")
#            cur_bit_state[i] = 0  # Default to 0 if not found
#
#    # Log the current GPIO state before making changes
#    # print(f"Current GPIO state: {cur_bit_state}")
#
#    # Apply changes based on input_data
#    for i, new_state in enumerate(input_data):
#        if new_state is None:  # Skip if no change
#            continue
#
#        gpio = gpio_pins[i]
#        if cur_bit_state[i] != new_state:  # Only update if different
#            os.system(f'echo {new_state} > /sys/class/gpio/{gpio}/value')
#            # cur_bit_state[i] = new_state  # Update local state
#
#    # Apply changes to GPIO LEDs
#    for i, new_state in enumerate(input_data):
#        if new_state is None:
#            continue
#
#        gpio = gpio_leds[i]
#        os.system(f'echo {new_state} > /sys/class/gpio/{gpio}/value')
#
#    # Log the event to the database
#    try:
#        # print("Connecting to the database for logging...")
#        connection = pymysql.connect(
#            db='smart_db', 
#            user='root', 
#            passwd='rlh@admin', 
#            host='localhost', 
#            unix_socket="/var/lib/mysql/mysql.sock"
#        )
#        # print("Connected to the database.")
#
#        with connection.cursor() as cursor:
#            for i, new_state in enumerate(input_data):
#                if new_state is None:
#                    continue
#
#                if cur_bit_state[i] != new_state:
#                    print(f"Logging to DB: Triggered Relay {i+1} to {'On' if new_state == 1 else 'Off'} by {source} via MQTT")
#                    log_text = f"Triggered Relay {i+1} to {'On' if new_state == 1 else 'Off'} by {source} via MQTT"
#                    cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
#                    cursor.execute(f"UPDATE output SET status={new_state} WHERE id={i};")
#
#            # Keep only the latest 150 entries
#            cursor.execute("UPDATE updated SET status=1;")
#            cursor.execute("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);")
#            connection.commit()
#            # print("Database changes committed.")
#
#    except pymysql.MySQLError as e:
#        pass
#        # print(f"Error logging to the database: {e}")
#
#    finally:
#        if connection:
#            connection.close()
#            #print("Database connection closed.")

# Function to update the MQTT connection status in the database
def update_connection_status(status):
    """Update the connection status in the mqtt_sub_conf table."""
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
            
# MQTT Callback when client connects to the broker
def on_connect(client, userdata, flags, rc):
    # debug_log(f"MQTT on_connect called with rc={rc}")
    if rc == 0:
        debug_log("Connected to MQTT Broker!")
        update_connection_status(1)  # Update status to connected
        client.subscribe(MQTT_TOPIC, qos=MQTT_QOS)  # Subscribe to the topic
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

# Parse JSON message format
def parse_json(msg):
    """Parse JSON format messages and return destination, source, and input_data."""
    try:
        msg_json = json.loads(msg)
        destination = msg_json.get("destination", [])
        source = msg_json.get("source", "")
        input_data = [None] * 24

        # Parse input data from the JSON message
        for key, value in msg_json.items():
            if key.startswith("INPUT"):
                index = int(key[5:]) - 1  # Extract the number from "INPUTn"
                if 0 <= index < 24:
                    input_data[index] = int(value)

        return destination, source, input_data
    except json.JSONDecodeError as e:
        debug_log(f"Error parsing JSON message: {e}")
        return None, None, [None] * 24

# Parse plain text message format
def parse_plain_text(msg):
    """Parse plain text messages with or without newlines and return destination, source, and input_data."""
    destination, source = None, None
    input_data = [None] * 24  # Default input_data with None

    # Normalize input: Replace newlines with spaces for consistent splitting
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

    # Extract input data
    for index, value in input_matches:
        index = int(index) - 1  # Convert to zero-based index
        if 0 <= index < 24:
            input_data[index] = int(value)

    return destination, source, input_data


# MQTT message callback
def on_message(client, userdata, msg):
    """Handle incoming MQTT messages and trigger GPIO control."""
    # debug_log(f"Received MQTT message: {msg.payload.decode()}")
    try:
        msg_str = msg.payload.decode()
        if msg_str.startswith('{'):
            destination, source, input_data = parse_json(msg_str)
        else:
            destination, source, input_data = parse_plain_text(msg_str)
        
        # Get the local IP dynamically from the MQTT client
        local_ip = get_local_ip(client)
        if local_ip is None:
            # debug_log("Unable to retrieve local IP. Ignoring message.")
            return
        
        # Get sub_allowed_ip from the client object
        sub_allowed_ip = getattr(client, "sub_allowed_ip", [])
        
        # debug_log(f"Source: {source}\nDestination: {destination}\nInput Data: {input_data}\n")
        
        # Get the local IP dynamically from the MQTT client
        local_ip = get_local_ip(client)
        
        # Check if local IP is in destination and source is in allowed IPs
        if local_ip in destination and source in sub_allowed_ip:
            # debug_log("Valid message received. Processing GPIO control...")
            # Control the GPIO pins based on the parsed input
            set_gpio_log(input_data, source)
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
