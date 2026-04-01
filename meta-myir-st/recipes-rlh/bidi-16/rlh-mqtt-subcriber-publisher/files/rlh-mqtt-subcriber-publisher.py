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
        self.terminal = sys.stdout  # Standard terminal output (console)
        self.log = open(filename, "w")  # Log file where output will be written
    
    def write(self, message):
        self.terminal.write(message)  # Print to console
        self.log.write(message)  # Write to log file
    
    def flush(self):
        self.terminal.flush()  # Ensure the console is flushed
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
    mqtt_conf = {}
    sub_allowed_ip = []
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
            # Fetch MQTT configuration from the 'mqtt_conf' table
            # debug_log("Fetching parameters from 'mqtt_conf' table...")
            cursor.execute('SELECT * FROM mqtt_conf LIMIT 1;')
            row = cursor.fetchone()
            if row:
                mqtt_conf = row
            
            # Fetch allowed IP addresses from the 'sub_allowed_ip' table
            # debug_log("Fetching allowed IPs from 'sub_allowed_ip' table...")
            cursor.execute('SELECT ip FROM sub_allowed_ip;')
            sub_allowed_ip = [row['ip'] for row in cursor.fetchall()]
            
            # Fetch allowed IP addresses from the 'pub_allowed_ip' table
            # debug_log("Fetching allowed IPs from 'pub_allowed_ip' table...")
            cursor.execute('SELECT ip FROM pub_allowed_ip;')
            pub_allowed_ip = [row['ip'] for row in cursor.fetchall()]
        
    except pymysql.MySQLError as e:
        pass
        # debug_log(f"Error fetching data from the database: {e}")
    finally:
        if connection:
            connection.close()
            # debug_log("Database connection closed.")
    
    return mqtt_conf, sub_allowed_ip, pub_allowed_ip
    
# Function to fetch invert and pair from table input in the database
def fetch_bit_invert_pair():
    """Fetch invert and pair from the input table every 5 seconds and return them as lists."""
    invert_list = []
    pair_list = []

    try:
        # Connect to the database
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )

        with connection.cursor() as cursor:
            # Fetch invert and pair columns
            sql = "SELECT invert, pair FROM input LIMIT 12"
            cursor.execute(sql)
            results = cursor.fetchall()

            # Extract values into lists
            invert_list = [row[0] for row in results]
            pair_list = [row[1] for row in results]

            # debug_log(f"Fetched invert: {invert_list}")
            # debug_log(f"Fetched pair: {pair_list}")

    except pymysql.MySQLError as e:
        debug_log(f"Database error: {e}")

    finally:
        if connection:
            connection.close()
            # debug_log("Database connection closed.")

    # Return the lists
    return invert_list, pair_list    

# Function to control GPIO pins and log events
def set_gpio_log(input_data, source):
    connection = None
    
    gpio_pins = ["PE10", "PD14", "PG7", "PE11","PE10", "PD14", "PG7", "PE11","PE10", "PD14", "PG7", "PE11"]
    gpio_leds = ["PD12", "PE8",  "PI0", "PG12","PD12", "PE8",  "PI0", "PG12","PD12", "PE8",  "PI0", "PG12"]
    
    # Current state of each GPIO pin
    cur_bit_state = [0] * 12

    # Read the current state of GPIO pins
    for i, gpio in enumerate(gpio_pins):
        try:
            with open(f'/sys/class/gpio/{gpio}/value', 'r') as f:
                cur_bit_state[i] = int(f.read().strip())
        except FileNotFoundError:
            # print(f"GPIO pin {gpio} not found.")
            cur_bit_state[i] = 0  # Default to 0 if not found

    # Log the current GPIO state before making changes
    # print(f"Current GPIO state: {cur_bit_state}")

    # Apply changes based on input_data
    for i, new_state in enumerate(input_data):
        if new_state is None:  # Skip if no change
            continue

        gpio = gpio_pins[i]
        if cur_bit_state[i] != new_state:  # Only update if different
            os.system(f'echo {new_state} > /sys/class/gpio/{gpio}/value')
            # cur_bit_state[i] = new_state  # Update local state

    # Apply changes to GPIO LEDs
    for i, new_state in enumerate(input_data):
        if new_state is None:
            continue

        gpio = gpio_leds[i]
        os.system(f'echo {new_state} > /sys/class/gpio/{gpio}/value')

    # Log the event to the database
    try:
        # print("Connecting to the database for logging...")
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        # print("Connected to the database.")

        with connection.cursor() as cursor:
            for i, new_state in enumerate(input_data):
                if new_state is None:
                    continue

                if cur_bit_state[i] != new_state:
                    print(f"Logging to DB: Triggered Relay {i+1} to {'On' if new_state == 1 else 'Off'} by {source} via MQTT")
                    log_text = f"Triggered Relay {i+1} to {'On' if new_state == 1 else 'Off'} by {source} via MQTT"
                    cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                    cursor.execute(f"UPDATE output SET status={new_state} WHERE id={i};")

            # Keep only the latest 150 entries
            cursor.execute("UPDATE updated SET status=1;")
            cursor.execute("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM (SELECT id FROM event_log ORDER BY id DESC LIMIT 150) a);")
            connection.commit()
            # print("Database changes committed.")

    except pymysql.MySQLError as e:
        pass
        # print(f"Error logging to the database: {e}")

    finally:
        if connection:
            connection.close()
            #print("Database connection closed.")

# Function to update the MQTT connection status in the database
def update_connection_status(status):
    """Update the connection status in the mqtt_conf table."""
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
            sql = "UPDATE mqtt_conf SET connection = %s;"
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
        input_data = [None] * 12

        # Parse input data from the JSON message
        for key, value in msg_json.items():
            if key.startswith("INPUT"):
                index = int(key[5:]) - 1  # Extract the number from "INPUTn"
                if 0 <= index < 12:
                    input_data[index] = int(value)

        return destination, source, input_data
    except json.JSONDecodeError as e:
        debug_log(f"Error parsing JSON message: {e}")
        return None, None, [None] * 12

# Parse plain text message format
def parse_plain_text(msg):
    """Parse plain text messages with or without newlines and return destination, source, and input_data."""
    destination, source = None, None
    input_data = [None] * 12  # Default input_data with None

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
        if 0 <= index < 12:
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
        
def check_input_changed(input_invert, last_bit_state):
    gpio_pins = ["PE0", "PD15", "PI2", "PC13","PE0", "PD15", "PI2", "PC13","PE0", "PD15", "PI2", "PC13"]
    cur_input_state = [0] * 12
    changed_bits = [None] * 12  # Store changed bits, keep None for unchanged ones

    # Read the current state of GPIO pins
    for i, gpio in enumerate(gpio_pins):
        try:
            with open(f'/sys/class/gpio/{gpio}/value', 'r') as f:
                cur_input_state[i] = 1 - int(f.read().strip())
        except FileNotFoundError:
            print(f"GPIO pin {gpio} not found.")
            cur_input_state[i] = 0  # Default to 0 if not found
        
        # Apply invert logic
        if input_invert[i] == 1:
            cur_input_state[i] = 1 - cur_input_state[i]
    
    # Check for changes and store only the differences
    for i in range(12):
        if last_bit_state[i] is None or cur_input_state[i] != last_bit_state[i]:
            changed_bits[i] = cur_input_state[i]
    
    # Return new GPIO state and changed bits
    return cur_input_state, changed_bits  

def generate_mqtt_message(client, pub_allowed_ip, input_pair, changed_bits, MQTT_MS_TYPE):
    """
    Generate an MQTT message in either JSON or plain text format.
    
    Parameters:
    - pub_allowed_ip (list): List of allowed IPs to receive the message.
    - input_pair (list): List indicating whether to include each input (1 = include, 0 = exclude).
    - changed_bits (list): List containing changed GPIO values (None if unchanged).
    - MQTT_MS_TYPE (int): 0 for plain text, 1 for JSON.
    - local_ip (str): Local IP address of the source.
    
    Returns:
    - str: The generated message in the specified format.
    """
    # Get the local IP address using the client
    local_ip = get_local_ip(client) or "Unknown"
    
    # Construct the message dictionary
    message = {
        "destination": pub_allowed_ip,
        "source": local_ip
    }
    
    # Add changed bits if input_pair is 1
    for i, (pair, bit) in enumerate(zip(input_pair, changed_bits), start=1):
        if pair == 1 and bit is not None:
            message[f"INPUT{i}"] = bit
    
    # Generate message in requested format
    if MQTT_MS_TYPE == 1:
        # Plain text format
        msg_str = f"destination:{', '.join(pub_allowed_ip)}\n"
        msg_str += f"source:{local_ip}\n"
        for key, value in message.items():
            if key.startswith("INPUT"):
                msg_str += f"{key}:{value}\n"
        return msg_str.strip()
    else:
        # JSON format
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
    mqtt_conf, sub_allowed_ip, pub_allowed_ip = fetch_parameters()
    input_invert, input_pair = fetch_bit_invert_pair()
    
    # print(f"MQTT Configuration: {mqtt_conf}")  # Print MQTT configuration
    # print(f"Allowed IPs: {sub_allowed_ip}")  # Print allowed IPs for subscription

    if not mqtt_conf:
        # print("No MQTT configuration found.")
        return
        
    if mqtt_conf.get("enable") != 1:
        debug_log("MQTT client is disabled in configuration.")    
        return;     # Exit if "enable" is set
    
    global MQTT_HOST, MQTT_PORT, MQTT_TOPIC, MQTT_QOS
    MQTT_HOST = mqtt_conf.get("broker", "localhost")
    MQTT_PORT = mqtt_conf.get("port", 1883)
    MQTT_TOPIC = mqtt_conf.get("topic", "mqtt_topic")
    MQTT_QOS = int(mqtt_conf.get("qos", 1))
    MQTT_CLIENT_ID = mqtt_conf.get("client_id", "rlhrelay");
    MQTT_LOGIN = mqtt_conf.get("login", 0);
    MQTT_USERNAME = mqtt_conf.get("username", "");
    MQTT_PASSWORD = mqtt_conf.get("password", "");
    MQTT_MS_TYPE = mqtt_conf.get("msg", 0);
    
    # TLS parameters
    MQTT_TLS_ENABLE = mqtt_conf.get("tls", 0)  # 1 to enable TLS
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

    # Store the state of GPIOs
    cur_input_bit_state = [1] * 12 
    changed_bits = [None] * 12   
    
    cur_input_bit_state, changed_bits = check_input_changed(input_invert, cur_input_bit_state)    
    last_bit_fetch_time = time.time()
    # Now that the client is connected, run indefinitely
    while True:
        current_time = time.time()  # Track the time when fetch_bit_invert_pair was last called
        
        # Call check_input_changed every 100ms
        cur_input_bit_state, changed_bits = check_input_changed(input_invert, cur_input_bit_state)
        if changed_bits != [None]*12:
            print(f"changed_bits: {changed_bits}")  # Print input_pair
            message = generate_mqtt_message(client, pub_allowed_ip, input_pair, changed_bits, MQTT_MS_TYPE)
            publish_mqtt_message(client, MQTT_TOPIC, message, MQTT_QOS)
            changed_bits = [None] * 12
        # Sleep for 200ms (0.2 seconds) to ensure the GPIO check is called at the right interval
        time.sleep(0.5)  # 500ms = 0.5 seconds            
            
        # Call fetch_bit_invert_pair every 5 seconds
        if current_time - last_bit_fetch_time >= 5:
            input_invert, input_pair = fetch_bit_invert_pair()
            last_bit_fetch_time = current_time  # Update the time
    
            
    # Now that the client is connected, run indefinitely
    while True:
        time.sleep(1)

if __name__ == "__main__":
    # Run the MQTT client
    mqtt_main()
