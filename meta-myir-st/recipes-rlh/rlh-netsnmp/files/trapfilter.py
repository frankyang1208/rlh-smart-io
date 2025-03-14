#!/usr/bin/env python3
import os
import re
import pymysql
from dataclasses import dataclass

# Define the TrapAlarm data class to store the alarm parameters
@dataclass
class TrapAlarm:
    enable: int
    source_ip: str
    version:int
    generic_trap_t: int
    enterprise_oid: str
    agent_address: str
    specific_trap_num: int
    trap_oid: str
    trapvalue: int

# Define the mapping of generic_trap_t to OID patterns
oid_patterns = {
    0: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.1",  # Cold Start
    1: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.2",  # Warm Start
    2: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.3",  # Link Down
    3: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.4",  # Link Up
    4: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.5",  # Authentication Failure
    5: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.6",  # EgpNeighborLoss
}

# Define OIDs for readability
oids = {
    "agent_address": ".1.3.6.1.6.3.18.1.3.0",
    "community": ".1.3.6.1.6.3.18.1.4.0",
    "enterprise_oid": ".1.3.6.1.6.3.1.1.4.3.0"
}

# Function to fetch trap alarms from the database
def fetch_trap_alarms():
    """Fetch records from trap_alarm_on and trap_alarm_off tables."""
    connection = None
    trap_alarms_on = []
    trap_alarms_off = []
    
    try:
        # Establish the database connection
        print("Connecting to the database...")
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        print("Connected to the database.")
        with connection.cursor() as cursor:
            # Fetch trap alarms from the 'trap_alarm_on' table
            print("Fetching trap alarms from the 'trap_alarm_on' table...")
            cursor.execute('SELECT * FROM trap_alarm_on;')
            rows_on = cursor.fetchall()
            trap_alarms_on = [
                TrapAlarm(
                    enable=row[1],
                    version=row[2],
                    source_ip=row[9] or "0.0.0.0",
                    generic_trap_t=row[5],
                    enterprise_oid=row[3] or "",
                    agent_address=row[4] or "",
                    specific_trap_num=row[6] or 0,
                    trap_oid=row[7] or "",
                    trapvalue=row[8] or 0,
                ) for row in rows_on
            ]
            
            # Fetch trap alarms from the 'trap_alarm_off' table
            print("Fetching trap alarms from the 'trap_alarm_off' table...")
            cursor.execute('SELECT * FROM trap_alarm_off;')
            rows_off = cursor.fetchall()
            trap_alarms_off = [
                TrapAlarm(
                    enable=row[1],
                    version=row[2],
                    source_ip=row[9] or "0.0.0.0",
                    generic_trap_t=row[5],
                    enterprise_oid=row[3] or "",
                    agent_address=row[4] or "",
                    specific_trap_num=row[6] or 0,
                    trap_oid=row[7] or "",
                    trapvalue=row[8] or 0,
                ) for row in rows_off
            ]
            print(f"Fetched {len(trap_alarms_off)} trap alarms from 'trap_alarm_off'.")
    except pymysql.MySQLError as e:
        print(f"Error fetching data from the database: {e}")
    finally:
        if connection:
            connection.close()
            print("Database connection closed.")
    
    return trap_alarms_on, trap_alarms_off

# Function to set a bit at a given position (0-based index)
def set_bit(byte, bit_position):
    return byte | (1 << bit_position)

# Function to clear a bit at a given position (0-based index)
def clear_bit(byte, bit_position):
    return byte & ~(1 << bit_position)
    
def set_gpio_log(turn_on_bit: int, turn_off_bit: int):
    connection = None
    gpio_pins = ["PG7", "PE11", "PE0", "PD15", "PI2", "PC13", "PE10", "PD14"]
    gpio_leds = ["PH4", "PD2", "PD12", "PI0", "PI7", "PC8", "PE8", "PG12"]
    
    # Create variable to hold the current state of each GPIO pin
    cur_bit_state = [0] * 8
    
    # Read the current state of GPIO pins
    for i, gpio in enumerate(gpio_pins):
        try:
            with open(f'/sys/class/gpio/{gpio}/value', 'r') as f:
                cur_bit_state[i] = int(f.read().strip())
        except FileNotFoundError:
            print(f"GPIO pin {gpio} not found.")
            cur_bit_state[i] = 0  # Default to 0 if not found

    # Log current state before setting new values
    print(f"Current GPIO state: {cur_bit_state}")
    
    for i, gpio in enumerate(gpio_pins):
        if turn_on_bit & (1 << i):  # Check if the bit is set in turn_on_bit
            if cur_bit_state[i] != 1:  # Only set to 1 if it's not already 1
                os.system(f'echo 1 > /sys/class/gpio/{gpio}/value')
        if turn_off_bit & (1 << i):  # Check if the bit is set in turn_off_bit
            if cur_bit_state[i] != 0:  # Only set to 0 if it's not already 0
                os.system(f'echo 0 > /sys/class/gpio/{gpio}/value')  
    for i, gpio in enumerate(gpio_leds):
        if turn_on_bit & (1 << i):  # Check if the bit is set in turn_on_bit
            if cur_bit_state[i] != 1:  # Only set to 1 if it's not already 1
                os.system(f'echo 1 > /sys/class/gpio/{gpio}/value')
        if turn_off_bit & (1 << i):  # Check if the bit is set in turn_off_bit
            if cur_bit_state[i] != 0:  # Only set to 0 if it's not already 0
                os.system(f'echo 0 > /sys/class/gpio/{gpio}/value')
    # Start to log the state
    try:
        # Establish the database connection
        print("Connecting to the database...")
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        print("Connected to the database.")

        with connection.cursor() as cursor:
            print("Logging bit changed status...")
            for i in range(8): 
                if turn_on_bit & (1 << i):
                    if cur_bit_state[i] != 1:  # Only log if it's not already 1                    
                        log_text = f"Trap Received: Triggered Relay {i+1} to On"
                        cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                        cursor.execute(f"UPDATE output SET status=1 WHERE id={i};")
                if turn_off_bit & (1 << i): 
                    if cur_bit_state[i] != 0:  # Only log if it's not already 0                 
                        log_text = f"Trap Received: Triggered Relay {i+1} to Off"
                        cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                        cursor.execute(f"UPDATE output SET status=0 WHERE id={i};")
                    
            cursor.execute(f"UPDATE updated SET status=1;")
            cursor.execute("DELETE FROM event_log WHERE id NOT IN (SELECT id FROM ( SELECT id FROM event_log ORDER BY id DESC LIMIT 150)a);")
            connection.commit()  # Commit changes to the database
            print("Database changes committed.")

    except pymysql.MySQLError as e:
        print(f"Database error: {e}")
    
    finally:
        if connection:
            connection.close()
            print("Database connection closed.")            

# Function to analyze SNMP trap log and trigger alarms
def analyze_snmp_traps(trap_alarms_on_list, trap_alarms_off_list):
    """Analyze the SNMP trap log and set alarms based on matching conditions."""
    turn_on_bit = 0b00000000  # Initial byte (8 bits) for turn on
    turn_off_bit = 0b00000000  # Initial byte (8 bits) for turn off
    incoming_version = 0;
    
    try:
        print("Opening the SNMP trap log file...")
        with open("/var/log/snmptrapd/snmptrapd.log", 'r') as log:
            for line in log:
                print(f"Analyzing log line: {line.strip()}")
                                
                for i in range(len(trap_alarms_on_list)):
                #for i in range(0,1):
                    for j, trap_alarm_para in enumerate([trap_alarms_on_list[i], trap_alarms_off_list[i]]):
                        if trap_alarm_para.enable == 0:
                            print(f"Skipping alarm {i} because it is disabled.")
                            continue  # Skip if alarm is disabled
                        
                        pos = 0  # Initialize the position for searching
                        # Extract the source IP
                        match = re.search(r"\[(\d+\.\d+\.\d+\.\d+)\]", line)
                        if match:
                            source_ip = match.group(1)
                            pos = match.end()  # Update position to continue searching from here
                            print(f"Found source IP: {source_ip}")
                        else:
                            print("No source IP found in this line.")
                            continue  # Skip if no source IP is found
                        
                        if trap_alarm_para.source_ip != "0.0.0.0":
                            if source_ip != trap_alarm_para.source_ip:
                                print(f"Source IP {source_ip} does not match the expected {trap_alarm_para.source_ip}. Skipping.")
                                continue  # Skip the line if the source IP doesn't match
                        # find the version the incoming trap version
                        match = re.search(rf"{re.escape(oids['agent_address'])} (\d+\.\d+\.\d+\.\d+)", line)
                        if match:
                            incoming_version = 0;
                        else:
                            incoming_version = 1;      
                        
                        # Check generic trap type and corresponding OID pattern
                        if trap_alarm_para.generic_trap_t in oid_patterns:
                            match = re.search(oid_patterns[trap_alarm_para.generic_trap_t], line[pos:])
                            if not match:
                                print(f"Pattern for generic trap {trap_alarm_para.generic_trap_t} not found. Skipping.")
                                continue  # Skip if pattern doesn't match
                            pos += match.end()  # Update position
                            print(f"Pattern for generic trap {trap_alarm_para.generic_trap_t} matched.")

                        # Check for special case for OID with .0.0 for SNMPv1
                        elif trap_alarm_para.generic_trap_t == 6:
                            match = re.search(rf"{re.escape(trap_alarm_para.enterprise_oid + '.0.0')}", line[pos:])
                            if not match:
                                print(f"Special case OID {trap_alarm_para.enterprise_oid + '.0.0'} not found. Skipping.")
                                continue  # Skip if no match
                            pos += match.end()  # Update position
                            match = re.search(rf"{re.escape(trap_alarm_para.trap_oid)} {re.escape(trap_alarm_para.trapvalue)}", line[pos:])
                            if not match:
                                print(f"Trap OID and value not found for {trap_alarm_para.trap_oid} {trap_alarm_para.trapvalue}. Skipping.")
                                continue  # Skip if no match
                        
                        # Additional checks for SNMPv1/v2c/v3 OID and trap values
                        if trap_alarm_para.version == 0 and incoming_version == 0:  # Only for SNMPv1
                            if trap_alarm_para.trap_oid:
                                match = re.search(rf"{re.escape(trap_alarm_para.trap_oid)}", line[pos:])
                                if match:
                                    pos += match.end()  # Update position
                                    print(f"Trap OID {trap_alarm_para.trap_oid} matched.")
                                else:
                                    print(f"Trap OID {trap_alarm_para.trap_oid} not found. Skipping.")
                                    continue
                            
                            if trap_alarm_para.trapvalue:
                                match = re.search(rf"{re.escape(trap_alarm_para.trapvalue)}", line[pos:])
                                if match:
                                    pos += match.end()  # Update position
                                    print(f"Trap value {trap_alarm_para.trapvalue} matched.")
                                else:
                                    print(f"Trap value {trap_alarm_para.trapvalue} not found. Skipping.")
                                    continue
                            
                            # Check if agent address matches
                            match = re.search(rf"{re.escape(oids['agent_address'])} (\d+\.\d+\.\d+\.\d+)", line[pos:])
                            if match and match.group(1) == trap_alarm_para.agent_address:
                                pos += match.end()  # Update position
                                print(f"Agent address {trap_alarm_para.agent_address} matched.")
                            else:
                                print("Agent address not matched. Skipping.")
                                continue
                        
                            # Check for enterprise OID match
                            match = re.search(rf"{re.escape(oids['enterprise_oid'])} {re.escape(trap_alarm_para.enterprise_oid)}", line[pos:])
                            #match = re.search(rf"{re.escape(oids['enterprise_oid'])}", line[pos:])
                            if match:
                                pos += match.end()  # Update position
                                #match = re.search(rf"{re.escape(trap_alarm_para.enterprise_oid)}", line[pos:])
                                #if match:
                                #    print(f"Enterprise OID {trap_alarm_para.enterprise_oid} matched.")
                                #else:
                                #    continue                           
                            else:
                                print(f"Enterprise OID {trap_alarm_para.enterprise_oid} not matched. Skipping.")
                                continue  # Continue to the next line if no match
                        elif trap_alarm_para.version != 0 and incoming_version == 1: # SNMPv2/SNMPv3
                            if trap_alarm_para.trap_oid:
                                match = re.search(rf"{re.escape(trap_alarm_para.trap_oid)}", line[pos:])
                                if match:
                                    pos += match.end()  # Update position
                                    print(f"Trap OID {trap_alarm_para.trap_oid} matched.")
                                else:
                                    print(f"Trap OID {trap_alarm_para.trap_oid} not found. Skipping.")
                                    continue
                            
                            if trap_alarm_para.trapvalue:
                                match = re.search(rf"{re.escape(trap_alarm_para.trapvalue)}", line[pos:])
                                if match:
                                    pos += match.end()  # Update position
                                    print(f"Trap value {trap_alarm_para.trapvalue} matched.")
                                else:
                                    print(f"Trap value {trap_alarm_para.trapvalue} not found. Skipping.")
                                    continue  
                        else:
                            continue                        

                        # If we reached here, the trap matched, so trigger relay actions
                        print(f"matched everything!!!.")
                        if j == 0:  # Turn on the i-th relay
                            turn_on_bit = set_bit(turn_on_bit, i)
                        else:  # Turn off the i-th relay
                            turn_off_bit = set_bit(turn_off_bit, i)
    
    except FileNotFoundError:
        print("SNMP trap log file not found.")
    
    return turn_on_bit, turn_off_bit

# Main function to fetch trap alarms and analyze SNMP traps
def main():
    # Fetch trap alarm configurations from the database
    trap_alarms_on_list, trap_alarms_off_list = fetch_trap_alarms()
    
    # Analyze the SNMP traps and get the updated relay control bits
    turn_on_bit, turn_off_bit = analyze_snmp_traps(trap_alarms_on_list, trap_alarms_off_list)
    
    # Print the results as binary values
    print(f"Turn On Bit: {bin(turn_on_bit)}")
    print(f"Turn Off Bit: {bin(turn_off_bit)}")
    set_gpio_log(turn_on_bit, turn_off_bit);

# Run the main function if the script is executed directly
if __name__ == "__main__":
    main()
