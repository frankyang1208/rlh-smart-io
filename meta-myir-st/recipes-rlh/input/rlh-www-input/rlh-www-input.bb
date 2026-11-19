SUMMARY = "Install Nginx configuration and web pages"

DESCRIPTION = "Install Nginx configuration and web pages"
#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"
PV = "0.1"
PR = "v1"

SRC_URI = " \
       file://nginx.conf \
       file://php-fpm.conf \
       file://www.conf \
       file://default_server \
       file://http.enable \
       file://https.enable \
       file://http_https.enable \
       file://client.crt \
       file://client.key \
       file://server.crt \
       file://server.key \
       file://ca.crt \
       file://ca.key \
       file://opcua_ca.crt \
       file://opcua_ca.key \
       file://opcua_ca_cert.der \
       file://www \
       file://supplicant \
       file://php.ini \
       file://broker-server.cnf \
       file://broker-server.crt \
       file://mosquitto.conf \
       file://passwd \
       file://my.cnf \
       file://create_self-signed.py \
       file://localhost.cnf \
          "

         
S = "${WORKDIR}"

inherit extrausers

# EXTRA_USERS_PARAMS = " groupadd www-data; \
#                        useradd -g www-data -p '' www-data; \
#                        usermod -a -G www-data root \
#                      "
EXTRA_USERS_PARAMS = " \
    groupadd www-data; \
    useradd -g www-data -d /var/www -s /bin/sh www-data; \
    usermod -a -G www-data root; \
"                     

do_install (){
        install -d ${D}/etc/ssl/certs
        install -m 0644 ${S}/broker-server.cnf ${D}/etc/ssl/certs/
        install -m 0644 ${S}/broker-server.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/server.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/certs/
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/client.key ${D}/etc/ssl/certs/
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/ca.key ${D}/etc/ssl/certs/
        
        install -m 0644 ${S}/opcua_ca.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/opcua_ca.key ${D}/etc/ssl/certs/
        install -m 0644 ${S}/opcua_ca_cert.der ${D}/etc/ssl/certs/
        
        #install -d ${D}/etc/apache2
        #install -m 0644 ${S}/httpd.conf ${D}/etc/apache2/
        
        install -d ${D}/etc
        install -m 0644 ${S}/php-fpm.conf ${D}/etc/
        install -m 0644 ${S}/nginx.conf ${D}/etc/
        install -m 0644 ${S}/http.enable ${D}/etc/
        install -m 0644 ${S}/https.enable ${D}/etc/
        install -m 0644 ${S}/http_https.enable ${D}/etc/
        
        install -d ${D}/etc/php-fpm.d
        install -m 0644 ${S}/www.conf ${D}/etc/php-fpm.d/
        
        install -d ${D}/etc/nginx
        install -m 0644 ${S}/nginx.conf ${D}/etc/nginx/
        
        # Nginx site configs
        install -d ${D}/etc/nginx/site-available
        install -m 0644 ${S}/default_server ${D}/etc/nginx/site-available/
        
        install -d ${D}/etc/nginx/sites-available
        install -m 0644 ${S}/default_server ${D}/etc/nginx/sites-available/
        
        # Enable the site by symlinking it
        install -d ${D}/etc/nginx/sites-enabled
        ln -sf ../sites-available/default_server ${D}/etc/nginx/sites-enabled/default_server
        
        install -d ${D}/etc
        install -m 0644 ${S}/my.cnf ${D}/etc/
        
        install -d ${D}/etc/nginx/certs
        install -m 0644 ${S}/server.crt ${D}/etc/nginx/certs/
        install -m 0644 ${S}/server.key ${D}/etc/nginx/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/nginx/certs/
        # install -m 0644 ${S}/ca.key ${D}/etc/nginx/certs/
        
        install -d ${D}/etc/ssl/input/certs
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/input/certs/
        install -m 0644 ${S}/client.key ${D}/etc/ssl/input/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/input/certs/
        
        install -d ${D}/etc/ssl/dnp/certs
        install -m 0644 ${S}/server.crt ${D}/etc/ssl/dnp/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/dnp/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/dnp/certs/
        # install -m 0644 ${S}/ca.key ${D}/etc/ssl/dnp/certs/
        
        install -d ${D}/etc/ssl/radius/certs
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/radius/certs/
        install -m 0644 ${S}/client.key ${D}/etc/ssl/radius/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/radius/certs/
        # install -m 0644 ${S}/ca.key ${D}/etc/ssl/radius/certs/
        
        install -d ${D}/etc/ssl/mqtt/certs
        install -m 0644 ${S}/broker-server.crt ${D}/etc/ssl/mqtt/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/mqtt/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/mqtt/certs/
        
        install -d ${D}/etc/mosquitto
        install -m 0644 ${S}/mosquitto.conf ${D}/etc/mosquitto/
        install -m 0644 ${S}/broker-server.cnf ${D}/etc/mosquitto/ 
        install -m 0644 ${S}/passwd ${D}/etc/mosquitto/
        
        install -d ${D}/etc/ssl/opcua/certs
        install -d -m 0777 ${D}/etc/ssl/opcua/certs/trustlist
        install -d ${D}/etc/ssl/opcua/certs/tool 
        
        install -m 0644 ${S}/create_self-signed.py ${D}/etc/ssl/opcua/certs/tool/
        install -m 0644 ${S}/localhost.cnf ${D}/etc/ssl/opcua/certs/tool/
        
        # install -d ${D}/etc/ssl/supplicant/certs
        # cp --preserve=mode,timestamps -R ${S}/supplicant/* ${D}/etc/ssl/supplicant/certs
        # 
        # 
        # #install -d ${D}/etc/apache2/extra
        # #install -m 0644 ${S}/httpd-ssl.conf ${D}/etc/apache2/extra/
        # 
        # install -d ${D}/var/www
        # 
        # cp --preserve=mode,timestamps -R ${S}/www/* ${D}/var/www
        # 
        # install -d ${D}/etc/php/apache2-php8
        # install -m 0644 ${S}/php.ini ${D}/etc/php/apache2-php8/
        # 
        # install -d ${D}/usr/local/update
        # install -d ${D}/usr/local/update/tmp_chunks
        #   
        # chmod 0755 ${D}/usr/local/update
        # chmod 0755 ${D}/usr/local/update/tmp_chunks
        
        install -d ${D}/etc/ssl/supplicant/certs
        cp --preserve=mode,timestamps -R ${S}/supplicant/* ${D}/etc/ssl/supplicant/certs
        
        install -d ${D}/var/www
        cp --preserve=mode,timestamps -R ${S}/www/* ${D}/var/www
        
        install -d ${D}/etc/php/apache2-php8
        install -m 0644 ${S}/php.ini ${D}/etc/php/apache2-php8/
        
        install -d ${D}/usr/local/update
        install -d ${D}/usr/local/update/tmp_chunks
        
        chmod 0777 ${D}/usr/local/update
        chmod 0777 ${D}/usr/local/update/tmp_chunks
        
        # PHP session directory
        install -d -m 0777 ${D}/var/lib/php/sessions
        
        install -d -m 0755 ${D}/etc/ssl/mqtt/certs/aws
        install -d -m 0755 ${D}/etc/ssl/mqtt/certs/azure
}

            
FILES:${PN} += " \
             /etc/ssl/certs/* \  
             /etc/php-fpm.conf \
             /etc/nginx/nginx.conf \
             /etc/php-fpm.d/www.conf \
             /etc/http.enable \
             /etc/https.enable \
             /etc/http_https.enable \
             /etc/nginx/site-available/default_server \
             /etc/nginx/sites-enabled/default_server \
             /etc/nginx/certs/* \
             /etc/my.cnf \
             /etc/ssl/input/certs/* \
             /etc/ssl/dnp/certs/* \
             /etc/ssl/radius/certs/* \
             /etc/ssl/supplicant/certs/* \
             /var/www/* \
             /etc/php/apache2-php8/php.ini \
             /etc/ssl/mqtt/certs/* \
             /etc/mosquitto/mosquitto.conf \
             /etc/mosquitto/passwd \
             /etc/mosquitto/broker-server.cnf \
             /usr/local/update \
             /usr/local/update/tmp_chunks \
             /var/lib/php/sessions \
             /etc/ssl/opcua/certs/tool/* \
             /etc/ssl/mqtt/certs/aws \
             /etc/ssl/mqtt/certs/azure \
             "              

RDEPENDS:${PN} = " "

# pkg_postinst_ontarget:${PN}() {
#     mkdir -p /usr/local/update/tmp_chunks
#     chown -R www-data:www-data /usr/local/update
#     chmod 0777 /usr/local/update
#     chmod 0777 /usr/local/update/tmp_chunks 
#     chown -R www-data:www-data /var/www/
#     chmod -R 0777 /var/www/upload/
#     chmod 0755 /var/www/reboot.php
#     mkdir -p /var/lib/php/sessions
#     chown www-data:www-data /var/lib/php/sessions
#     chmod 700 /var/lib/php/sessions
# }

pkg_postinst_ontarget:${PN}() {

    # Safety check for runtime installation
    mkdir -p /usr/local/update/tmp_chunks
    chown -R www-data:www-data /usr/local/update
    chmod 0777 /usr/local/update
    chmod 0777 /usr/local/update/tmp_chunks

    chown -R www-data:www-data /var/www

    if [ -d /var/www/upload ]; then
        chmod 0777 /var/www/upload
    fi

    chmod 0755 /var/www/reboot.php

    mkdir -p /var/lib/php/sessions
    chown www-data:www-data /var/lib/php/sessions
    chmod 0777 /var/lib/php/sessions
    
    # ----- NEW: Set permissions for AWS certificates directory -----
    # Create directory if it doesn't exist
    mkdir -p /etc/ssl/mqtt/certs/aws
    # Set ownership to www-data:www-data
    chown -R www-data:www-data /etc/ssl/mqtt/certs/aws
    chmod 775 /etc/ssl/mqtt/certs/aws
    
     mkdir -p /etc/ssl/mqtt/certs/azure
    # Set ownership to www-data:www-data
    chown -R www-data:www-data /etc/ssl/mqtt/certs/azure
    # Set permissions: 775 (rwxrwxr-x) so www-data and group can read/write
    chmod 775 /etc/ssl/mqtt/certs/azure
    # Also ensure parent directories have proper permissions for traversal
    chmod 755 /etc/ssl/mqtt
    chmod 755 /etc/ssl/mqtt/certs
}
