# Recipe created by recipetool
# This is the basis of a recipe and may need further editing in order to be fully functional.
# (Feel free to remove these comments when editing.)

# WARNING: the following LICENSE and LIC_FILES_CHKSUM values are best guesses - it is
# your responsibility to verify that the values are complete and correct.

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# No information for SRC_URI yet (only an external source tree was specified)

SRC_URI = " \
           file://analog-output.c  \
           file://analog-output.h  \
           file://snmpd.conf  \
           file://snmptrapd.conf \
           file://snmptrapd.service \
           file://script.sh \
           file://trapfilter.py \
           file://subagent.service \
           file://RLH-ANALOG-OUTPUT.txt \
           "
S = "${WORKDIR}"

# Ensure Net-SNMP is in the DEPENDS    

DEPENDS += " net-snmp mariadb openssl systemd"

inherit autotools pkgconfig 

do_configure[depends] += "net-snmp:do_populate_sysroot"

do_compile() {
    NET_SNMP_CFLAGS=$(net-snmp-config --cflags)
    NET_SNMP_LIBS=$(net-snmp-config --libs)
    
    ${CC} ${CFLAGS} \
          -I${NET_SNMP_CFLAGS} \
          -I${STAGING_INCDIR}/mysql \
          -I${STAGING_INCDIR}/openssl \
          -o snmp_subagent  ${S}/analog-output.c ${NET_SNMP_LIBS} -L${STAGING_LIBDIR} -lz -lmysqlclient -lpthread \
          -lnetsnmpagent -lnetsnmphelpers
}

#do_install() {
#
#}

do_install (){
        install -d ${D}${sbindir}
        install -m 0755 ${B}/snmp_subagent ${D}${sbindir}/snmp_subagent
        
        install -d ${D}${bindir}
        install -m 0755 ${S}/script.sh ${D}${bindir}/script.sh
        install -m 0755 ${S}/trapfilter.py ${D}${bindir}/trapfilter.py
        
        install -d ${D}${sysconfdir}/snmp
        install -m 0655 ${S}/snmpd.conf ${D}${sysconfdir}/snmp/snmpd.conf
        install -m 0655 ${S}/snmptrapd.conf ${D}${sysconfdir}/snmp/snmptrapd.conf
        install -m 0655 ${S}/RLH-ANALOG-OUTPUT.txt ${D}${sysconfdir}/snmp/RLH-ANALOG-OUTPUT.txt
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/subagent.service  ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/snmptrapd.service  ${D}${systemd_system_unitdir}
        
         # Create tmpfiles.d configuration to handle /var/log/snmptrapd
         install -d ${D}${sysconfdir}/tmpfiles.d
         echo "d /var/log/snmptrapd 0755 root root -" > ${D}${sysconfdir}/tmpfiles.d/snmptrapd.conf
         echo "f /var/log/snmptrapd/snmptrapd.log 0644 root root -" >> ${D}${sysconfdir}/tmpfiles.d/snmptrapd.conf
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "subagent.service snmptrapd.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${sbindir}/snmp_subagent \
             ${systemd_system_unitdir}/subagent.service \
             ${systemd_system_unitdir}/snmptrapd.service \
             ${bindir}/script.sh \
             ${bindir}/trapfilter.sh \
             ${sysconfdir}/snmp/snmpd.conf \
             ${sysconfdir}/snmp/snmptrapd.conf \
             ${sysconfdir}/snmp/RLH-ANALOG-OUTPUT.txt \
             ${sysconfdir}/tmpfiles.d/snmptrapd.conf \
             " 
             
RDEPENDS:${PN} = "bash python3-core"
