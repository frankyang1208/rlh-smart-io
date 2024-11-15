#!/usr/bin/python3
# coding:utf-8

import smtplib
import sys
import re
import time
import pymysql.cursors
from email.mime.multipart import MIMEMultipart
from email.mime.text import MIMEText
from email.utils import formatdate
from email.header import Header
  
def run():
    time.sleep(15)
    while True:
        connection = pymysql.connect(
            db='smart_db', 
            user='root', 
            passwd='rlh@admin', 
            host='localhost', 
            unix_socket="/var/lib/mysql/mysql.sock"
        )
    
        try:
            with connection.cursor() as cursor:
                while True:
                    sql = 'SELECT * FROM email_cnf;'
                    cursor.execute(sql)
                    data = cursor.fetchall()
                    enable   = data[0][0]
                    encrpt   = data[0][1]
                    smtphost = data[0][3]
                    port     = data[0][4]
                    username = data[0][5]
                    password = data[0][6]
                    fromMail = data[0][7]
                    toMail   = data[0][8]
                    ccMail   = data[0][9]
                    
                    if enable == 1:
                	      sql_email = "SELECT * FROM email_content;"
                	      cursor.execute(sql_email)
                	      cnt = cursor.fetchall()
                	      if not cnt:
                	          time.sleep(3)
                	          #print 'I am sleeping 3s'
                	      else: 
                	          for i in range(len(cnt)):
                	              mail = MIMEMultipart()
                	              mail["Subject"] = cnt[i][3];
                	              mail["From"] = fromMail
                	              mail["To"] = toMail
                	              mail["Cc"] = ccMail
                	              body = MIMEText(cnt[i][4], 'plain', 'utf-8')
                	              mail.attach(body)
                	              mail["Date"] = formatdate()
                	              receiver = toMail +  ',' + ccMail
                	              try:
                	          	      if encrpt == 0:
                	          	  	      smtp = smtplib.SMTP(smtphost,port)
                	          	  	      #smtp.set_debuglevel(1)
                	          	  	      smtp.ehlo()
                	          	  	      if username and password:
                	          	  	          smtp.login(username,password)
                	          	      else:
                	          	  	      smtp = smtplib.SMTP(smtphost,port)
                	          	  	      #smtp.set_debuglevel(1)
                	          	  	      smtp.starttls()
                	          	  	      smtp.ehlo()
                	          	  	      smtp.login(username,password)
                	          	      smtp.sendmail(fromMail,re.split('[,; ]', receiver), mail.as_string())
                	          	      smtp.close()
                	          	      del_sql = "delete from email_content where id=%d" % (cnt[i][0])
                	          	      #print del_sql
                	          	      cursor.execute(del_sql)
                	          	      #print "OK and removed from list!"
                	              except Exception as e:
                	          	      print("Error:", e)
                    else:
                        time.sleep(3);
                        #print 'Waiting 3 seconds...'
        except Exception as e:
        	time.sleep(3); 
        	connection.rollback()  # roll back
        finally:
            cursor.close()
            connection.close()

if __name__=='__main__':
    #createDaemon()
    run()
