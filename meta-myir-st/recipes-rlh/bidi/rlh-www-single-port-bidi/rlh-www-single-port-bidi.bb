SUMMARY = "Install apache2 configuration and web pages"

DESCRIPTION = "Install apache2 configuration and web pages"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
PV = "0.1"
PR = "v1"

SRC_URI = " \
	   file://httpd.conf  \
	   file://httpd-ssl.conf \
       file://client.crt \
       file://client.key \
       file://server.crt \
       file://server.key \
       file://ca.crt \
       file://ca.key \
       file://www \
       file://supplicant \
       file://php.ini \
       file://broker-server.cnf \
       file://broker-server.crt \
       file://mosquitto.conf \
       file://passwd \
       "

         
S = "${WORKDIR}"

inherit extrausers

EXTRA_USERS_PARAMS = " groupadd www-data; \
                       useradd -g www-data -p '' www-data; \
                       usermod -a -G www-data root \
                     "

do_install (){
        install -d ${D}/etc/ssl/certs
        install -m 0644 ${S}/broker-server.cnf ${D}/etc/ssl/certs/
        install -m 0755 ${S}/broker-server.crt ${D}/etc/ssl/certs/
        install -m 0755 ${S}/server.crt ${D}/etc/ssl/certs/
        install -m 0755 ${S}/server.key ${D}/etc/ssl/certs/
        install -m 0755 ${S}/client.crt ${D}/etc/ssl/certs/
        install -m 0755 ${S}/client.key ${D}/etc/ssl/certs/
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/certs/
        install -m 0755 ${S}/ca.key ${D}/etc/ssl/certs/ 
        
        install -d ${D}/etc/apache2
        install -m 0755 ${S}/httpd.conf ${D}/etc/apache2/
        
        install -d ${D}/etc/apache2/certs
        install -m 0755 ${S}/server.crt ${D}/etc/apache2/certs/
        install -m 0755 ${S}/server.key ${D}/etc/apache2/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/apache2/certs/
        # install -m 0755 ${S}/ca.key ${D}/etc/apache2/certs/
        
        install -d ${D}/etc/ssl/input/certs
        install -m 0755 ${S}/client.crt ${D}/etc/ssl/input/certs/
        install -m 0755 ${S}/client.key ${D}/etc/ssl/input/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/input/certs/
        
        install -d ${D}/etc/ssl/output/certs
        install -m 0755 ${S}/server.crt ${D}/etc/ssl/output/certs/
        install -m 0755 ${S}/server.key ${D}/etc/ssl/output/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/output/certs/
        
        install -d ${D}/etc/ssl/dnp/certs
        install -m 0755 ${S}/server.crt ${D}/etc/ssl/dnp/certs/
        install -m 0755 ${S}/server.key ${D}/etc/ssl/dnp/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/dnp/certs/
        # install -m 0755 ${S}/ca.key ${D}/etc/ssl/dnp/certs/
        
        install -d ${D}/etc/ssl/radius/certs
        install -m 0755 ${S}/client.crt ${D}/etc/ssl/radius/certs/
        install -m 0755 ${S}/client.key ${D}/etc/ssl/radius/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/radius/certs/
        # install -m 0755 ${S}/ca.key ${D}/etc/ssl/radius/certs/
        
        install -d ${D}/etc/ssl/mqtt/certs
        install -m 0755 ${S}/broker-server.crt ${D}/etc/ssl/mqtt/certs/
        install -m 0755 ${S}/server.key ${D}/etc/ssl/mqtt/certs/ 
        install -m 0755 ${S}/ca.crt ${D}/etc/ssl/mqtt/certs/
        
        install -d ${D}/etc/mosquitto
        install -m 0755 ${S}/mosquitto.conf ${D}/etc/mosquitto/
        install -m 0755 ${S}/broker-server.cnf ${D}/etc/mosquitto/ 
        install -m 0755 ${S}/passwd ${D}/etc/mosquitto/
        
        install -d ${D}/etc/ssl/supplicant/certs
        cp --preserve=mode,timestamps -R ${S}/supplicant/* ${D}/etc/ssl/supplicant/certs
        #install -m 0755 ${S}/client.crt ${D}/etc/ssl/supplicant/certs/
        #install -m 0755 ${S}/client.key ${D}/etc/ssl/supplicant/certs/ 
        #install -m 0755 ${S}/ca.crt ${D}/etc/ssl/supplicant/certs/
        #install -m 0755 ${S}/ca.key ${D}/etc/ssl/supplicant/certs/
        

        install -d ${D}/etc/apache2/extra
        install -m 0755 ${S}/httpd-ssl.conf ${D}/etc/apache2/extra/

        install -d ${D}/var/www

        cp --preserve=mode,timestamps -R ${S}/www/* ${D}/var/www

        install -d ${D}/etc/php/apache2-php8
        install -m 0755 ${S}/php.ini ${D}/etc/php/apache2-php8/
}

#FILES:${PN} += " \
#             /etc/apache2/httpd.conf \
#	         /etc/apache2/extra/httpd-ssl.conf \
#             /etc/apache2/certs/server.crt \
#             /etc/apache2/certs/server.key \
#             /etc/apache2/certs/ca.crt \
#             /etc/ssl/input/certs/client.crt \
#             /etc/ssl/input/certs/client.key \
#             /etc/ssl/input/certs/ca.crt \
#             /etc/ssl/output/certs/server.crt \
#             /etc/ssl/output/certs/server.key \
#             /etc/ssl/output/certs/ca.crt \
#             /etc/ssl/dnp/certs/server.crt \
#             /etc/ssl/dnp/certs/server.key \
#             /etc/ssl/dnp/certs/ca.crt \
#             /etc/ssl/radius/certs/client.crt \
#             /etc/ssl/radius/certs/client.key \
#             /etc/ssl/radius/certs/ca.crt \
#             /etc/ssl/supplicant/certs/client.crt \
#             /etc/ssl/supplicant/certs/client.key \
#             /etc/ssl/supplicant/certs/ca.crt \
#             /var/www/* \
#             /etc/php/apache2-php8/php.ini \
#             /etc/ssl/mqtt/certs/broker-server.crt \
#             /etc/ssl/mqtt/certs/ca.crt \
#             /etc/mosquitto/mosquitto.conf \
#             /etc/mosquitto/passwd \
#             /etc/mosquitto/broker-server.cnf \
#             " 
            
FILES:${PN} += " \
             /etc/apache2/httpd.conf \
	         /etc/apache2/extra/httpd-ssl.conf \
             /etc/apache2/certs/* \
             /etc/ssl/input/certs/* \
             /etc/ssl/output/certs/* \
             /etc/ssl/dnp/certs/* \
             /etc/ssl/radius/certs/* \
             /etc/ssl/supplicant/certs/* \
             /var/www/* \
             /etc/php/apache2-php8/php.ini \
             /etc/ssl/mqtt/certs/* \
             /etc/mosquitto/mosquitto.conf \
             /etc/mosquitto/passwd \
             /etc/mosquitto/broker-server.cnf \
             "              

RDEPENDS:${PN} = " "

pkg_postinst_ontarget:${PN}() {
    chown -R www-data:www-data /var/www/
    chmod -R 0777 /var/www/upload/
    chmod 0755 /var/www/reboot.php
    mkdir -p /var/lib/php/sessions
    chown www-data:www-data /var/lib/php/sessions
    chmod 700 /var/lib/php/sessions
}
