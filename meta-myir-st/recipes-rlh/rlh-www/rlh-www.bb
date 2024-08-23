SUMMARY = "Install apache2 configuration and web pages"

DESCRIPTION = "Install apache2 configuration and web pages"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
PV = "0.1"
PR = "v1"

SRC_URI = " \
	   file://httpd.conf  \
	   file://httpd-ssl.conf \
           file://www \
           file://php.ini \
          "

         
S = "${WORKDIR}"

inherit extrausers

EXTRA_USERS_PARAMS = " groupadd www-data; \
                       useradd -g www-data -p '' www-data; \
                       usermod -a -G www-data root \
                     "

do_install (){
        
        install -d ${D}/etc/apache2
        install -m 0755 ${S}/httpd.conf ${D}/etc/apache2/

        install -d ${D}/etc/apache2/extra
        install -m 0755 ${S}/httpd-ssl.conf ${D}/etc/apache2/extra/

        install -d ${D}/var/www

        cp --preserve=mode,timestamps -R ${S}/www/* ${D}/var/www

        install -d ${D}/etc/php/apache2-php8
        install -m 0755 ${S}/php.ini ${D}/etc/php/apache2-php8/
}



FILES:${PN} += " \
             /etc/apache2/httpd.conf \
	     /etc/apache2/extra/httpd-ssl.conf \
             /var/www/* \
             /etc/php/apache2-php8/php.ini \
             " 

RDEPENDS:${PN} = " "

pkg_postinst_ontarget:${PN}() {
    chown -R www-data:www-data /var/www/
    chmod -R 0777 /var/www/upload/
    chmod 0755 /var/www/reboot.php
}
