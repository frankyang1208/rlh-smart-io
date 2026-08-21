#!/usr/bin/env python3
import os
import re
import pymysql
from dataclasses import dataclass
from typing import List, Optional

@dataclass
class TrapAlarm:
    enable: int
    source_ip: str
    version: int
    generic_trap_t: int
    enterprise_oid: str
    agent_address: str
    specific_trap_num: int
    trap_oid: str

oid_patterns = {
    0: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.1",
    1: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.2",
    2: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.3",
    3: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.4",
    4: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.5",
    5: r"\.1\.3\.6\.1\.6\.3\.1\.1\.5\.6",
}

oids = {
    "agent_address": ".1.3.6.1.6.3.18.1.3.0",
    "community": ".1.3.6.1.6.3.18.1.4.0",
    "enterprise_oid": ".1.3.6.1.6.3.1.1.4.3.0"
}

def fetch_analog_trap_parameters() -> List[TrapAlarm]:
    trap_analog_para = []
    connection = None
    print("[DEBUG] Connecting to database to fetch trap analog parameters...")
    try:
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        with connection.cursor() as cursor:
            cursor.execute('SELECT * FROM trap_analog_output LIMIT 4;')
            rows = cursor.fetchall()
            trap_analog_para = [
                TrapAlarm(
                    enable=row[1],
                    version=row[2],
                    source_ip=row[9] or "0.0.0.0",
                    generic_trap_t=row[5],
                    enterprise_oid=row[3] or "",
                    agent_address=row[4] or "",
                    specific_trap_num=row[6] or 0,
                    trap_oid=row[7] or "",
                ) for row in rows
            ]
        print(f"[DEBUG] Fetched {len(trap_analog_para)} trap analog parameters from DB.")
    except pymysql.MySQLError as e:
        print(f"[ERROR] Database error while fetching trap parameters: {e}")
    finally:
        if connection:
            connection.close()
            print("[DEBUG] Database connection closed after fetching parameters.")
    return trap_analog_para

# def set_analog_input_data_log(ai_data):
#     connection = None
#     print("[DEBUG] Connecting to database to update analog input data log...")
#     try:
#         connection = pymysql.connect(
#             db='smart_db',
#             user='root',
#             passwd='rlh@admin',
#             host='localhost',
#             unix_socket="/var/lib/mysql/mysql.sock"
#         )
# 
#         with connection.cursor() as cursor:
#             cursor.execute("SELECT id, set_value FROM analog_output ORDER BY id ASC LIMIT 4;")
#             rows = cursor.fetchall()
#             db_values = {row[0]: float(row[1]) for row in rows}
# 
#             for i, new_value in enumerate(ai_data):
#                 if new_value is None:
#                     print(f"[DEBUG] AO{i+1} new value is None; skipping update.")
#                     continue
#                 db_index = i + 1
#                 db_value = db_values.get(db_index)
#                 if db_value is None or abs(db_value - new_value) > 0.001:
#                     log_text = f"AO{db_index} is set value: {new_value:.3f} via trap receiver"
#                     cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
#                     cursor.execute("UPDATE analog_output SET set_value = %s WHERE id = %s;", (new_value, db_index))
#                     print(f"[DEBUG] AO{db_index} updated from {db_value} to {new_value:.3f}")
#                 else:
#                     print(f"[DEBUG] AO{db_index} unchanged (DB: {db_value}, New: {new_value:.3f})")
# 
#             cursor.execute("""
#                 DELETE FROM event_log 
#                 WHERE id NOT IN (
#                     SELECT id FROM (
#                         SELECT id FROM event_log ORDER BY id DESC LIMIT 150
#                     ) AS temp
#                 );
#             """)
#             connection.commit()
#             print("[DEBUG] Database committed after updating analog input data log.")
# 
#     except pymysql.MySQLError as e:
#         print(f"[ERROR] MySQL error while updating analog input data log: {e}")
#     finally:
#         if connection:
#             connection.close()
#             print("[DEBUG] Database connection closed after updating data log.")

def set_analog_input_data_log(ai_data):
    connection = None
    print("[DEBUG] Connecting to database to update analog input data log...")
    try:
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock"
        )

        with connection.cursor() as cursor:
            # Fetch id, set_value, and source for the 4 analog output channels
            cursor.execute("SELECT id, set_value, source FROM analog_output ORDER BY id ASC LIMIT 4;")
            rows = cursor.fetchall()
            # Map id -> (set_value, source)
            db_info = {row[0]: (float(row[1]), row[2]) for row in rows}

            for i, new_value in enumerate(ai_data):
                if new_value is None:
                    print(f"[DEBUG] AO{i+1} new value is None; skipping update.")
                    continue
                db_index = i + 1
                info = db_info.get(db_index)
                if info is None:
                    print(f"[DEBUG] AO{db_index} not found in DB; skipping.")
                    continue
                db_value, source = info

                # Only allow update if source == 7 (SNMP Trap Receiver)
                if source != 7:
                    print(f"[DEBUG] AO{db_index} source is {source}, not 7; skipping update.")
                    continue

                if abs(db_value - new_value) > 0.001:
                    log_text = f"AO{db_index} is set value: {new_value:.3f} via trap receiver"
                    cursor.execute("INSERT INTO event_log (log_text) VALUES (%s);", (log_text,))
                    cursor.execute("UPDATE analog_output SET set_value = %s WHERE id = %s;", (new_value, db_index))
                    print(f"[DEBUG] AO{db_index} updated from {db_value} to {new_value:.3f}")
                else:
                    print(f"[DEBUG] AO{db_index} unchanged (DB: {db_value}, New: {new_value:.3f})")

            cursor.execute("""
                DELETE FROM event_log 
                WHERE id NOT IN (
                    SELECT id FROM (
                        SELECT id FROM event_log ORDER BY id DESC LIMIT 150
                    ) AS temp
                );
            """)
            connection.commit()
            print("[DEBUG] Database committed after updating analog input data log.")

    except pymysql.MySQLError as e:
        print(f"[ERROR] MySQL error while updating analog input data log: {e}")
    finally:
        if connection:
            connection.close()
            print("[DEBUG] Database connection closed after updating data log.")
            
def analyze_snmp_traps(trap_analog_output: List[TrapAlarm]) -> List[Optional[float]]:
    results = [None] * len(trap_analog_output)

    try:
        print("[DEBUG] Opening the SNMP trap log file...")
        with open("/var/log/snmptrapd/snmptrapd.log", 'r') as log:
            for line_num, line in enumerate(log, start=1):
                print(f"[DEBUG] Analyzing log line {line_num}: {line.strip()}")
                line_matched = False

                for i, trap in enumerate(trap_analog_output):
                    if trap.enable == 0:
                        print(f"[DEBUG] Skipping Analog {i+1} because it is disabled.")
                        continue

                    # Get source IP from square-bracket pattern
                    match = re.search(r"\[(\d+\.\d+\.\d+\.\d+)\]", line)
                    if match:
                        source_ip = match.group(1)
                        print(f"[DEBUG] Found source IP: {source_ip}")
                    else:
                        print(f"[DEBUG] No source IP found in line {line_num}. Skipping line.")
                        continue

                    if trap.source_ip != "0.0.0.0" and source_ip != trap.source_ip:
                        print(f"[DEBUG] Source IP {source_ip} does not match expected {trap.source_ip}. Skipping.")
                        continue

                    # Determine SNMP version
                    incoming_version = 0 if re.search(rf"{re.escape(oids['agent_address'])} \d+\.\d+\.\d+\.\d+", line) else 1
                    print(f"[DEBUG] Incoming SNMP version assumed as {incoming_version}")
                    
                    if trap.version != incoming_version:
                        continue
                        
                    # Initialize pos for this trap analysis
                    pos = 0
                        
                    if trap.version == 0:
                        if trap.generic_trap_t != 6:
                            match = re.search(oid_patterns[trap.generic_trap_t], line)
                            if not match:
                                continue  # Skip if pattern doesn't match
                            pos += match.end() 
                        else:
                            # Check for enterprise OID match
                            enterprise_oid_to_match = trap.enterprise_oid
                            if not enterprise_oid_to_match.startswith('.'):
                                enterprise_oid_to_match = '.' + enterprise_oid_to_match
                                
                            combined_oid = f"{enterprise_oid_to_match}.0.{trap.specific_trap_num}"
                            match = re.search(rf"{re.escape(combined_oid)}", line)
                            if not match:
                                continue  # Skip if pattern doesn't match
                            pos += match.end()                                 
                            
                        # Look up value that follows trap.trap_oid - handle both quoted and unquoted values
                        oid_val_match = re.search(rf"{re.escape(trap.trap_oid)}\s+(\"[^\"]+\"|\S+)", line)
                        if oid_val_match:
                            val_raw = oid_val_match.group(1).strip('"')
                            print(f"[DEBUG] Raw value extracted: '{val_raw}'")
                            
                            try:
                                # Try to parse as integer first
                                if re.fullmatch(r"[-+]?\d+", val_raw):
                                    results[i] = int(val_raw)
                                    print(f"[{i}] Parsed as integer: {results[i]}")
                                # Try to parse as float (including decimal numbers)
                                elif re.fullmatch(r"[-+]?\d*\.\d+", val_raw):
                                    results[i] = float(val_raw)
                                    print(f"[{i}] Parsed as float: {results[i]}")
                                # Handle octet strings that contain numeric values (like "16.6")
                                elif re.fullmatch(r"\"[-+]?\d*\.\d+\"", oid_val_match.group(1)) or re.fullmatch(r"\"[-+]?\d+\"", oid_val_match.group(1)):
                                    # Remove quotes and parse the numeric content
                                    numeric_content = val_raw.strip('"')
                                    if '.' in numeric_content:
                                        results[i] = float(numeric_content)
                                        print(f"[{i}] Parsed quoted float: {results[i]}")
                                    else:
                                        results[i] = int(numeric_content)
                                        print(f"[{i}] Parsed quoted integer: {results[i]}")
                                else:
                                    print(f"[{i}] Value '{val_raw}' is not numeric — skipping.")
                                    continue
                            except ValueError as ve:
                                print(f"[{i}] Value error while parsing '{val_raw}': {ve}")
                                continue
                        else:
                            print(f"[{i}] Failed to extract value after trap OID {trap.trap_oid}")
                            continue

                        # Check if agent address matches
                        match = re.search(r"\.1\.3\.6\.1\.6\.3\.18\.1\.3\.0\s+(\d+\.\d+\.\d+\.\d+)", line)
                        if match and match.group(1) == trap.agent_address:
                            pos += match.end()  # Update position
                            print(f"[DEBUG] Agent address {trap.agent_address} matched.")
                        else:
                            print(f"[DEBUG] Agent address not matched. Expected: {trap.agent_address}, Found: {match.group(1) if match else 'None'}")
                            continue 

                        # Check for enterprise OID match
                        enterprise_oid_to_match = trap.enterprise_oid.strip()
                        # Ensure it starts with a dot for consistent matching
                        if not enterprise_oid_to_match.startswith('.'):
                            enterprise_oid_to_match = '.' + enterprise_oid_to_match
                        
                        pattern = rf"{re.escape(oids['enterprise_oid'])}\s+\.?{re.escape(enterprise_oid_to_match.lstrip('.'))}\b"
                        match = re.search(pattern, line)
                        if match:
                            pos += match.end()  # Update position
                            print(f"[DEBUG] Enterprise OID {trap.enterprise_oid} matched.")
                        else:
                            print(f"[DEBUG] Enterprise OID {trap.enterprise_oid} not matched. Skipping.")
                            continue  # Skip this line if no match    

                        print(f"[DEBUG] Trap {i} matched on line {line_num}.")
                        line_matched = True

                    # Handle SNMP v2 (trap.version != 0)
                    elif trap.version == 1: 
                        if trap.generic_trap_t != 6:
                            match = re.search(oid_patterns[trap.generic_trap_t], line)
                            if not match:
                                print(f"[DEBUG] Pattern for generic trap {trap.generic_trap_t} not found. Skipping.")
                                continue  # Skip if pattern doesn't match
                            pos += match.end() 
                        else:
                            enterprise_oid_to_match = trap.enterprise_oid
                            if not enterprise_oid_to_match.startswith('.'):
                                enterprise_oid_to_match = '.' + enterprise_oid_to_match
                                
                            match = re.search(rf"{re.escape(enterprise_oid_to_match)}", line)
                            
                            if not match:
                                print(f"[DEBUG] Pattern for generic trap {trap.generic_trap_t} not found. Skipping.")
                                continue  # Skip if pattern doesn't match
                            pos += match.end()   
                            
                        # Look up value that follows trap.trap_oid - handle both quoted and unquoted values
                        oid_val_match = re.search(rf"{re.escape(trap.trap_oid)}\s+(\"[^\"]+\"|\S+)", line)
                        if oid_val_match:
                            val_raw = oid_val_match.group(1).strip('"')
                            print(f"[DEBUG] Raw value extracted: '{val_raw}'")
                            
                            try:
                                # Try to parse as integer first
                                if re.fullmatch(r"[-+]?\d+", val_raw):
                                    results[i] = int(val_raw)
                                    print(f"[{i}] Parsed as integer: {results[i]}")
                                # Try to parse as float (including decimal numbers)
                                elif re.fullmatch(r"[-+]?\d*\.\d+", val_raw):
                                    results[i] = float(val_raw)
                                    print(f"[{i}] Parsed as float: {results[i]}")
                                # Handle octet strings that contain numeric values (like "16.6")
                                elif re.fullmatch(r"\"[-+]?\d*\.\d+\"", oid_val_match.group(1)) or re.fullmatch(r"\"[-+]?\d+\"", oid_val_match.group(1)):
                                    # Remove quotes and parse the numeric content
                                    numeric_content = val_raw.strip('"')
                                    if '.' in numeric_content:
                                        results[i] = float(numeric_content)
                                        print(f"[{i}] Parsed quoted float: {results[i]}")
                                    else:
                                        results[i] = int(numeric_content)
                                        print(f"[{i}] Parsed quoted integer: {results[i]}")
                                else:
                                    print(f"[{i}] Value '{val_raw}' is not numeric — skipping.")
                                    continue
                            except ValueError as ve:
                                print(f"[{i}] Value error while parsing '{val_raw}': {ve}")
                                continue
                        else:
                            print(f"[{i}] Failed to extract value after trap OID {trap.trap_oid}")
                            continue    
                        print(f"[DEBUG] Trap {i} matched on line {line_num}.")
                        line_matched = True

                if not line_matched:
                    print(f"[DEBUG] No traps matched on line {line_num}.")

    except FileNotFoundError:
        print("[ERROR] SNMP trap log file not found.")
    
    return results

            
def main():
    print("[INFO] Starting trap analysis process...")
    trap_analog_output = fetch_analog_trap_parameters()
    print(f"[INFO] Trap analog output parameters: {trap_analog_output}")
    
    results = analyze_snmp_traps(trap_analog_output)
    print(f"[INFO] Trap analysis results: {results}")
    
    set_analog_input_data_log(results)
    print("[INFO] Trap analysis process completed.")

if __name__ == "__main__":
    main()
