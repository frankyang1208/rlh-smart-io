#!/usr/bin/python3
# coding:utf-8

import pymysql.cursors
import subprocess
import time
import os

def get_wpa_status(interface):
    """
    Run `wpa_cli -i <interface> status` and return the wpa_state value.
    """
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
            return None

        if not process.stdout:
            return None

        for line in process.stdout.splitlines():
            if "wpa_state=" in line:
                wpa_state = line.split("=")[1].strip()
                return wpa_state
    except Exception as e:
        pass
    return None

def get_method(cursor, db_id):
    """
    Query the `method` value from the database for a given id.
    """
    try:
        query = "SELECT method FROM network WHERE id = %s;"
        cursor.execute(query, (db_id,))
        result = cursor.fetchone()
        if result:
            return result["method"]
    except pymysql.MySQLError as err:
        pass
    return None

def update_8021x_status():
    # Initialize and connect to the MySQL database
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
                    try:
                        # Update the database with the extracted wpa_state
                        query = "UPDATE network SET status_8021x = %s WHERE id = %s;"
                        cursor.execute(query, (wpa_result, db_id))
                        connection.commit()  # Commit the transaction
                    except pymysql.MySQLError as err:
                        connection.rollback()  # Rollback the transaction in case of an error
    except pymysql.MySQLError as err:
        pass
    finally:
        # Safely close the cursor and connection
        if cursor:
            cursor.close()
        if connection:
            connection.close()

    # Determine wait time based on method values
    if method_values.get("eth0") == 0 and method_values.get("eth1") == 0:
        wait_time = 10  # Longer wait time (10 seconds)
    else:
        wait_time = 2  # Default wait time (2 seconds)
    
    return wait_time

if __name__ == "__main__":
    while True:
        wait_time = update_8021x_status()
        time.sleep(wait_time)
