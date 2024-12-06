#!/usr/bin/python3
# coding:utf-8

import pymysql.cursors
import subprocess
import time
import logging
import os

# Configure logging
logging.basicConfig(
    level=logging.DEBUG,  # 设置日志级别为 DEBUG，以便记录更多详细信息
    format='%(asctime)s - %(levelname)s - %(message)s',  # 日志格式
    handlers=[
        logging.FileHandler('/var/log/check-8021x-status.log'),  # 输出到文件
        logging.StreamHandler()  # 输出到控制台
    ]
)

def get_wpa_status(interface):
    """
    Run `wpa_cli -i <interface> status` and return the wpa_state value.
    """
    logging.debug(f"Checking WPA state for interface: {interface}")
    try:
        process = subprocess.run(
            ["/usr/sbin/wpa_cli", "-i", interface, "status"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            env={
                "PATH": "/usr/local/bin:/usr/bin:/bin:/usr/local/sbin:/usr/sbin:/sbin",
                "DBUS_SESSION_BUS_ADDRESS": "unix:path=/run/user/0/bus"
            }
        )

        # Check for errors
        if process.returncode != 0:
            logging.error(f"Error running wpa_cli for {interface}: {stderr}")
            return None

        if not process.stdout:
            logging.warning(f"No output from wpa_cli for {interface}")
            return None

        for line in process.stdout.splitlines():
            logging.debug(f"wpa_cli output: {line}")
            if "wpa_state=" in line:
                wpa_state = line.split("=")[1].strip()
                logging.info(f"WPA state for {interface}: {wpa_state}")
                return wpa_state
    except Exception as e:
        logging.error(f"Exception checking wpa_state for {interface}: {e}")
    return None

def get_method(cursor, db_id):
    """
    Query the `method` value from the database for a given id.
    """
    logging.debug(f"Querying method for db_id: {db_id}")
    try:
        query = "SELECT method FROM network WHERE id = %s;"
        cursor.execute(query, (db_id,))
        result = cursor.fetchone()
        if result:
            method = result["method"]
            logging.info(f"Retrieved method={method} for id={db_id}")
            return method
        logging.warning(f"No method found for id={db_id}")
    except pymysql.MySQLError as err:
        logging.error(f"Error retrieving method for id={db_id}: {err}")
    return None

def update_8021x_status():
    # Initialize and connect to the MySQL database
    logging.debug("Connecting to the database")
    connection = None
    cursor = None
    try:
        connection = pymysql.connect(
            db='smart_db',
            user='root',
            passwd='rlh@admin',
            host='localhost',
            unix_socket="/var/lib/mysql/mysql.sock",
            cursorclass=pymysql.cursors.DictCursor
        )
        cursor = connection.cursor()
        logging.info("Database connection established successfully")
        
        # Define interfaces and their corresponding IDs
        interfaces = [("eth0", 1), ("eth1", 2)]  

        # Check and update status for each interface
        method_values = {}  # Store method values for both interfaces
        for interface, db_id in interfaces:
            method = get_method(cursor, db_id)
            if method is not None:
                method_values[interface] = method
            else:
                method_values[interface] = 0  # Default to 0 if method not found

            if method == 1:  # Only check status if method is 1
                wpa_result = get_wpa_status(interface)
                if wpa_result:
                    logging.debug(f"Updating database with WPA state for {interface}: {wpa_result}")
                    try:
                        # Update the database with the extracted wpa_state
                        query = "UPDATE network SET status_8021x = %s WHERE id = %s;"
                        cursor.execute(query, (wpa_result, db_id))
                        # connection.commit()
                        logging.info(f"Database updated successfully for {interface} (id={db_id}) with status: {wpa_result}")
                    except pymysql.MySQLError as err:
                        connection.rollback()
                        logging.error(f"Error updating database for {interface} (id={db_id}): {err}")
                else:
                    logging.warning(f"No valid WPA state retrieved for {interface} (id={db_id})")
            else:
                logging.info(f"Skipping {interface} (id={db_id}) as method != 1")

        # Determine wait time based on method values
        if method_values.get("eth0") == 0 and method_values.get("eth1") == 0:
            logging.info("Both methods are 0. Setting a longer wait time.")
            wait_time = 10  # Longer wait time (10 seconds)
        else:
            wait_time = 2  # Default wait time (2 seconds)
        
        logging.debug(f"Determined wait time: {wait_time} seconds")
        return wait_time

    except pymysql.MySQLError as err:
        logging.error(f"Error connecting to database or executing query: {err}")
    finally:
        # Safely close the cursor and connection
        if cursor:
            cursor.close()
            logging.debug("Database cursor closed")
        if connection:
            connection.close()
            logging.debug("Database connection closed")

if __name__ == "__main__":
    logging.info("Starting 802.1x status updater")
    while True:
        wait_time = update_8021x_status()
        logging.debug(f"Sleeping for {wait_time} seconds")
        time.sleep(wait_time)
