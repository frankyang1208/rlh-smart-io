#!/usr/bin/python3
# coding:utf-8

import smtplib
import time
import pymysql.cursors
import re
from email.mime.multipart import MIMEMultipart
from email.mime.text import MIMEText
from email.utils import formatdate

def send_emails():
    """Fetch SMTP configuration and send emails from the queue."""
    print("Starting email sender service...")
    time.sleep(15)  # Initial delay before starting

    while True:
        try:
            print("Connecting to the database...")
            connection = pymysql.connect(
                db='smart_db', 
                user='root', 
                passwd='rlh@admin', 
                host='localhost', 
                unix_socket="/var/lib/mysql/mysql.sock"
            )
            print("Database connection established.")

            with connection.cursor() as cursor:
                # Fetch email configuration
                print("Fetching SMTP configuration from 'email_cnf' table...")
                cursor.execute('SELECT * FROM email_cnf LIMIT 1;')
                data = cursor.fetchone()

                if not data:
                    print("No email configuration found. Retrying in 3 seconds...")
                    time.sleep(3)
                    continue

                enable, encrpt, _, smtphost, port, username, password, fromMail, toMail, ccMail = data
                print(f"Fetched SMTP config: Host={smtphost}, Port={port}, Encryption={'TLS' if encrpt else 'None'}, User={username}")

                if enable != 1:
                    print("Email sending is disabled. Retrying in 3 seconds...")
                    time.sleep(3)
                    continue

                # Fetch emails from queue
                print("Fetching pending emails from 'email_content' table...")
                cursor.execute("SELECT * FROM email_content;")
                emails = cursor.fetchall()

                if not emails:
                    print("No pending emails. Retrying in 3 seconds...")
                    time.sleep(3)
                    continue

                print(f"Found {len(emails)} email(s) to send.")

                for email in emails:
                    email_id, _, _, subject, body_text = email
                    print(f"Processing Email ID {email_id}: Subject='{subject}'")

                    mail = MIMEMultipart()
                    mail["Subject"] = subject
                    mail["From"] = fromMail
                    mail["To"] = toMail
                    mail["Cc"] = ccMail or ""  # Handle empty CC
                    mail["Date"] = formatdate()
                    mail.attach(MIMEText(body_text, 'plain', 'utf-8'))

                    # Handle recipients properly
                    receiver_list = [toMail] + ([ccMail] if ccMail else [])
                    print(f"Recipients: To={toMail}, CC={ccMail}")

                    try:
                        print(f"Connecting to SMTP server: {smtphost}:{port}...")
                        if encrpt == 0:  # No encryption
                            smtp = smtplib.SMTP(smtphost, port)
                            smtp.set_debuglevel(1)  # Enable SMTP debug output
                            smtp.ehlo()
                            if username and password:
                                print(f"Logging in to SMTP server as {username}...")
                                smtp.login(username, password)
                        else:  # TLS encryption
                            smtp = smtplib.SMTP(smtphost, port)
                            # smtp.set_debuglevel(1)  # Enable SMTP debug output
                            smtp.starttls()
                            smtp.ehlo()
                            print(f"Logging in to SMTP server as {username}...")
                            smtp.login(username, password)

                        print(f"Sending email {email_id}...")
                        smtp.sendmail(fromMail, receiver_list, mail.as_string())
                        smtp.quit()
                        print(f"Email {email_id} sent successfully.")

                        # Delete email from queue after successful send
                        cursor.execute("DELETE FROM email_content WHERE id=%s", (email_id,))
                        connection.commit()
                        print(f"Email {email_id} removed from queue.")

                    except Exception as e:
                        print(f"Error sending email {email_id}: {e}")

        except Exception as e:
            print(f"Database connection error: {e}")
            time.sleep(3)  # Prevent fast looping on failure

        finally:
            try:
                connection.close()
                print("Database connection closed.")
            except:
                pass

if __name__ == '__main__':
    send_emails()
