SUMMARY = "Install apache2 configuration and web pages"

DESCRIPTION = "Install apache2 configuration and web pages"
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
       file://www \
       file://supplicant \
       file://php.ini \
       file://broker-server.cnf \
       file://broker-server.crt \
       file://mosquitto.conf \
       file://passwd \
       file://my.cnf \
       file://gpio_write.sh \
       file://dds_security \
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
        install -m 0644 ${S}/broker-server.crt ${D}/etc/ssl/certs/
        install -m 0644 ${S}/server.crt ${D}/etc/ssl/certs/
        install -m 0600 ${S}/server.key ${D}/etc/ssl/certs/
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/certs/
        install -m 0600 ${S}/client.key ${D}/etc/ssl/certs/
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/certs/
        install -m 0600 ${S}/ca.key ${D}/etc/ssl/certs/ 
        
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
        
        # Enable the site by symlinking it
        install -d ${D}/etc/nginx/sites-enabled
        ln -sf ../site-available/default_server ${D}/etc/nginx/sites-enabled/default_server
        
        install -d ${D}/etc
        install -m 0644 ${S}/my.cnf ${D}/etc/
        
        install -d ${D}/etc/nginx/certs
        install -m 0644 ${S}/server.crt ${D}/etc/nginx/certs/
        install -m 0644 ${S}/server.key ${D}/etc/nginx/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/nginx/certs/
        
        install -d ${D}/etc/ssl/input/certs
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/input/certs/
        install -m 0644 ${S}/client.key ${D}/etc/ssl/input/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/input/certs/
        
        install -d ${D}/etc/ssl/output/certs
        install -m 0644 ${S}/server.crt ${D}/etc/ssl/output/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/output/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/output/certs/
        
        install -d ${D}/etc/ssl/dnp/certs
        install -m 0644 ${S}/server.crt ${D}/etc/ssl/dnp/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/dnp/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/dnp/certs/
        
        install -d ${D}/etc/ssl/radius/certs
        install -m 0644 ${S}/client.crt ${D}/etc/ssl/radius/certs/
        install -m 0644 ${S}/client.key ${D}/etc/ssl/radius/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/radius/certs/
        
        install -d ${D}/etc/ssl/mqtt/certs
        install -m 0644 ${S}/broker-server.crt ${D}/etc/ssl/mqtt/certs/
        install -m 0644 ${S}/server.key ${D}/etc/ssl/mqtt/certs/ 
        install -m 0644 ${S}/ca.crt ${D}/etc/ssl/mqtt/certs/
        
        install -d ${D}/etc/mosquitto
        install -m 0644 ${S}/mosquitto.conf ${D}/etc/mosquitto/
        install -m 0644 ${S}/broker-server.cnf ${D}/etc/mosquitto/ 
        install -m 0644 ${S}/passwd ${D}/etc/mosquitto/
        
        install -d ${D}/etc/ssl/supplicant/certs
        cp --preserve=mode,timestamps -R ${S}/supplicant/* ${D}/etc/ssl/supplicant/certs
        
        install -d ${D}/etc/ssl/dds/certs/
        install -m 0644 ${S}/dds_security/ca/identity_ca_cert.pem ${D}/etc/ssl/dds/certs/
        install -m 0644 ${S}/dds_security/ca/permissions_ca_cert.pem ${D}/etc/ssl/dds/certs/
        
        install -m 0644 ${S}/dds_security/participants/publisher_part_cert.pem ${D}/etc/ssl/dds/certs/
        install -m 0644 ${S}/dds_security/participants/publisher_part_private_key.pem ${D}/etc/ssl/dds/certs/
        
        install -m 0644 ${S}/dds_security/participants/subscriber_part_cert.pem ${D}/etc/ssl/dds/certs/
        install -m 0644 ${S}/dds_security/participants/subscriber_part_private_key.pem ${D}/etc/ssl/dds/certs/
        
        install -m 0644 ${S}/dds_security/governance/governance_signed.p7s ${D}/etc/ssl/dds/certs/
        
        install -m 0644 ${S}/dds_security/permissions/permissions_publisher_signed.p7s ${D}/etc/ssl/dds/certs/
        install -m 0644 ${S}/dds_security/permissions/permissions_subscriber_signed.p7s ${D}/etc/ssl/dds/certs/
        
        
        install -d ${D}/etc/ssl/dds/certs/default/
        install -m 0644 ${S}/dds_security/ca/identity_ca_cert.pem ${D}/etc/ssl/dds/certs/default/
        install -m 0644 ${S}/dds_security/ca/permissions_ca_cert.pem ${D}/etc/ssl/dds/certs/default/
        
        install -m 0644 ${S}/dds_security/participants/publisher_part_cert.pem ${D}/etc/ssl/dds/certs/default/
        install -m 0644 ${S}/dds_security/participants/publisher_part_private_key.pem ${D}/etc/ssl/dds/certs/default/
        
        install -m 0644 ${S}/dds_security/participants/subscriber_part_cert.pem ${D}/etc/ssl/dds/certs/default/
        install -m 0644 ${S}/dds_security/participants/subscriber_part_private_key.pem ${D}/etc/ssl/dds/certs/default/
        
        install -m 0644 ${S}/dds_security/governance/governance_signed.p7s ${D}/etc/ssl/dds/certs/default/
        
        install -m 0644 ${S}/dds_security/permissions/permissions_publisher_signed.p7s ${D}/etc/ssl/dds/certs/default/
        install -m 0644 ${S}/dds_security/permissions/permissions_subscriber_signed.p7s ${D}/etc/ssl/dds/certs/default/
        
        install -d ${D}/var/www

        cp --preserve=mode,timestamps -R ${S}/www/* ${D}/var/www

        install -d ${D}/etc/php/apache2-php8
        install -m 0644 ${S}/php.ini ${D}/etc/php/apache2-php8/
        
        install -d ${D}${bindir}
        install -m 0755 ${S}/gpio_write.sh ${D}${bindir}/gpio_write.sh
        
        
        install -d ${D}/usr/local/update
        install -d ${D}/usr/local/update/tmp_chunks
          
        chmod 0755 ${D}/usr/local/update
        chmod 0755 ${D}/usr/local/update/tmp_chunks
}

FILES:${PN} += " \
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
             /etc/ssl/output/certs/* \
             /etc/ssl/dnp/certs/* \
             /etc/ssl/radius/certs/* \
             /etc/ssl/supplicant/certs/* \
             /etc/ssl/dds/certs/* \
             /var/www/* \
             /etc/php/apache2-php8/php.ini \
             /etc/ssl/mqtt/certs/* \
             /etc/mosquitto/mosquitto.conf \
             /etc/mosquitto/passwd \
             /etc/mosquitto/broker-server.cnf \
             ${bindir}/gpio_write.sh \
             /usr/local/update \
             /usr/local/update/tmp_chunks \             
             "              

RDEPENDS:${PN} = " "

pkg_postinst_ontarget:${PN}() {
    mkdir -p /usr/local/update/tmp_chunks
    chown -R www-data:www-data /usr/local/update
    chmod 0777 /usr/local/update
    chmod 0777 /usr/local/update/tmp_chunks 
    chown -R www-data:www-data /var/www/
    chmod -R 0777 /var/www/upload/
    chmod 0755 /var/www/reboot.php
    mkdir -p /var/lib/php/sessions
    chown www-data:www-data /var/lib/php/sessions
    chmod 700 /var/lib/php/sessions
}
