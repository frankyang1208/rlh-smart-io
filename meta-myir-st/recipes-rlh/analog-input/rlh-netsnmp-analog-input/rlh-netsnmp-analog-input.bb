SUMMARY = "Standalone SNMP AgentX Subagent for input8ch"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
           file://analoginput8ch.c  \
           file://analoginput8ch.h  \
           file://viewtable.h  \
           file://snmpd.conf  \
           file://subagent.service \
           file://RLH-ANALOG-INPUT.txt \
           "

S = "${WORKDIR}"

DEPENDS += "net-snmp mariadb openssl"

inherit pkgconfig

do_configure[depends] += "net-snmp:do_populate_sysroot"

do_compile() {
    NET_SNMP_CFLAGS=$(net-snmp-config --cflags)
    NET_SNMP_LIBS=$(net-snmp-config --libs)
    
    ${CC} ${CFLAGS} \
          -I${NET_SNMP_CFLAGS} \
          -I${STAGING_INCDIR}/mysql \
          -I${STAGING_INCDIR}/openssl \
          -o snmp_subagent  ${S}/analoginput8ch.c ${NET_SNMP_LIBS} -L${STAGING_LIBDIR} -lz -lmysqlclient -lpthread \
          -lnetsnmpagent -lnetsnmphelpers
}

#do_install() {
#
#}

do_install() {
    install -d ${D}${sbindir}
    install -m 0755 ${B}/snmp_subagent ${D}${sbindir}/snmp_subagent

    install -d ${D}${sysconfdir}/snmp
    install -m 0644 ${S}/snmpd.conf ${D}${sysconfdir}/snmp/snmpd.conf
    install -m 0644 ${S}/RLH-ANALOG-INPUT.txt ${D}${sysconfdir}/snmp/RLH-ANALOG-INPUT.txt
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/subagent.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "subagent.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
    ${sbindir}/snmp_subagent \
    ${sysconfdir}/snmp/snmpd.conf \
    ${sysconfdir}/snmp/RLH-ANALOG-INPUT.txt \
    ${systemd_system_unitdir}/subagent.service \
"
