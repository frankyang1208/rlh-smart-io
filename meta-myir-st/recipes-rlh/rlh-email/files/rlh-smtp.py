#!/usr/bin/python3
# coding:utf-8

import smtplib
import time
import pymysql.cursors
import re
from email.mime.multipart import MIMEMultipart
from email.mime.text import MIMEText
from email.utils import formatdate

def fetch_email_config():
    """Fetch SMTP configuration from the database."""
    try:
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        with connection.cursor() as cursor:
            cursor.execute('SELECT * FROM email_cnf LIMIT 1;')
            config = cursor.fetchone()
        connection.close()
        return config
    except Exception as e:
        print(f"Error fetching email config: {e}")
        return None
        
def fetch_pending_emails():
    """Fetch emails from the queue and delete them from the table."""
    try:
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
        with connection.cursor() as cursor:
            cursor.execute("SELECT * FROM email_content;")
            emails = cursor.fetchall()
            for email in emails:
                cursor.execute("DELETE FROM email_content WHERE id=%s", (email[0],))
            connection.commit()
        connection.close()
        return emails
    except Exception as e:
        print(f"Error fetching pending emails: {e}")
        return []        

def send_email(email, smtp_config):
    """Send an individual email."""
    email_id, _, _, subject, body_text = email
    enable, encrpt, _, smtphost, port, username, password, fromMail, toMail, ccMail = smtp_config
    
    mail = MIMEMultipart()
    mail["Subject"] = subject
    mail["From"] = fromMail
    mail["To"] = toMail
    mail["Cc"] = ccMail or ""
    mail["Date"] = formatdate()
    mail.attach(MIMEText(body_text, 'plain', 'utf-8'))
    
    receiver_list = [toMail] + ([ccMail] if ccMail else [])
    
    try:
        if encrpt == 0:  # No encryption
            smtp = smtplib.SMTP(smtphost, port)
            smtp.ehlo()
            if username and password:
                smtp.login(username, password)
        else:  # TLS encryption
            smtp = smtplib.SMTP(smtphost, port)
            smtp.starttls()
            smtp.ehlo()
            smtp.login(username, password)
        
        smtp.sendmail(fromMail, receiver_list, mail.as_string())
        smtp.quit()
        
        print(f"Email {email_id} sent successfully.")
        return True
    except Exception as e:
        print(f"Error sending email {email_id}: {e}")
        return False        

def process_email_queue(smtp_config):
    """Process the email queue and send emails."""
    time.sleep(15)  # Initial delay before starting

    if not smtp_config or smtp_config[0] != 1:
        print("Email sending disabled or config missing. Exiting...")
        return

    while True:
        emails = fetch_pending_emails()
        if not emails:
            print("No pending emails. Retrying in 3 seconds...")
            time.sleep(3)
            continue

        for email in emails:
            if send_email(email, smtp_config):
                try:
                    connection = pymysql.connect(
                        db='smart_db', 
                        user='root', 
                        passwd='rlh@admin', 
                        host='localhost', 
                        unix_socket="/var/lib/mysql/mysql.sock"
                    )
                    with connection.cursor() as cursor:
                        cursor.execute("DELETE FROM email_content WHERE id=%s", (email[0],))
                        connection.commit()
                    connection.close()
                except Exception as e:
                    print(f"Error deleting sent email {email[0]}: {e}")

def main():
    smtp_config = fetch_email_config()
    process_email_queue(smtp_config)

if __name__ == '__main__':
    main()