SUMMARY = "Copy pre defined database to the image"

DESCRIPTION = "RLH mysql database"
#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"

PV = "0.1"
PR = "v1"

SRC_URI = " \
           file://smart_db \
           file://mysql \
           file://performance_schema \
           file://rlh-db-init.service \
           file://rlh-db-init.sh \
          "
          
S = "${WORKDIR}"

inherit extrausers systemd

EXTRA_USERS_PARAMS = " groupadd mysql; \
                       useradd -g mysql -p '' mysql; \
                       usermod -a -G mysql root \
                     "

do_install (){
        # Install the main script
        install -d ${D}${bindir}
        install -m 0755 ${S}/rlh-db-init.sh ${D}${bindir}/rlh-db-init
        
        # Install systemd service file
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-db-init.service ${D}${systemd_system_unitdir}
        
        install -d ${D}/var/lib/mysql/smart_db
        install -d ${D}/var/lib/mysql/mysql
        install -d ${D}/var/lib/mysql/performance_schema
        
        cp --preserve=mode,timestamps -R ${S}/smart_db/* ${D}/var/lib/mysql/smart_db
        cp --preserve=mode,timestamps -R ${S}/mysql/* ${D}/var/lib/mysql/mysql
        cp --preserve=mode,timestamps -R ${S}/performance_schema/* ${D}/var/lib/mysql/performance_schema
}

SYSTEMD_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-db-init.service"
SYSTEMD_AUTO_ENABLE = "enable"

FILES:${PN} += " \
                ${bindir}/rlh-db-init \
                ${systemd_system_unitdir}/rlh-db-init.service \
                /var/lib/mysql/smart_db/* \
                /var/lib/mysql/mysql/* \
                /var/lib/mysql/performance_schema/* \
               " 

RDEPENDS:${PN} = " "

pkg_postinst_ontarget:${PN}() {
    chown -R mysql:mysql /var/lib/mysql/
}
