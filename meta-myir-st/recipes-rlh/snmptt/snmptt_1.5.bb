SUMMARY = "SNMP Trap Translator (SNMPTT)"
DESCRIPTION = "SNMPTT is an SNMP trap translator that can convert SNMP traps to human-readable format or forward them to syslog or other systems."

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
           file://snmptt \
           file://snmptt.ini \
           file://snmptt.service \
           file://snmpttconvert \
           file://snmptthandler \
           file://snmpttconvertmib \
           file://examples/snmptt.conf.generic \
           "

S = "${WORKDIR}"

inherit extrausers systemd

EXTRA_USERS_PARAMS = " groupadd snmptt; \
                       useradd -g snmptt -p '' snmptt; \
                       usermod -a -G snmptt root \
                     "
do_install (){
    # Install SNMPTT script
    install -d ${D}${sbindir}
    install -m 0755 ${S}/snmptt ${D}${sbindir}/snmptt
    install -m 0755 ${S}/snmptthandler ${D}${sbindir}/snmptthandler
    install -m 0755 ${S}/snmpttconvertmib ${D}${sbindir}/snmpttconvertmib
    
    # Create /etc/snmptt directory
    install -d ${D}${sysconfdir}/snmptt
    #chown -R snmptt:snmptt ${D}${sysconfdir}/snmptt
    #chmod 0750 ${D}${sysconfdir}/snmptt
    
    # Install the snmptt.ini file
    install -m 0644 ${S}/snmptt.ini ${D}${sysconfdir}/snmptt/snmptt.ini
    
    # Install the snmptt.conf file
    install -m 0644 ${S}/examples/snmptt.conf.generic ${D}${sysconfdir}/snmptt/snmptt.conf
    
    
    
    # Install the snmptt.service file
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/snmptt.service ${D}${systemd_system_unitdir}/
    
    # Create log folder /var/log/snmptt
    install -d ${D}/var/log/snmptt
    
    # Create spool folder /var/spool/snmptt
    install -d ${D}/var/spool/snmptt
    
}

SYSTEMD_SERVICE:${PN} = "snmptt.service"
SYSTEMD_AUTO_ENABLE = "disable"


pkg_postinst:${PN}() {
    if [ -d /etc/snmptt ]; then
        chown -R snmptt:snmptt /etc/snmptt/
        chmod -R 0750 /etc/snmptt/
    fi

    if [ -d /var/log/snmptt ]; then
        chown -R snmptt:snmptt /var/log/snmptt/
        chmod -R 0750 /var/log/snmptt/
    fi
    
    if [ -d /var/spool/snmptt ]; then
        chown -R snmptt:snmptt /var/spool/snmptt/
        chmod -R 0750 /var/spool/snmptt/
    fi
}

# Add Perl as a runtime dependency
RDEPENDS:${PN} = "perl" 

INSANE_SKIP:${PN} += "empty-dirs"

