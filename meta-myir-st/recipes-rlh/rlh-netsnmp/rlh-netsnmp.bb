# Recipe created by recipetool
# This is the basis of a recipe and may need further editing in order to be fully functional.
# (Feel free to remove these comments when editing.)

# WARNING: the following LICENSE and LIC_FILES_CHKSUM values are best guesses - it is
# your responsibility to verify that the values are complete and correct.

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# No information for SRC_URI yet (only an external source tree was specified)

SRC_URI = " \
           file://output8ch.c  \
           file://output8ch.h  \
           file://trap_receiver.c  \
           file://snmpd.conf  \
           file://trap_receiver.service \
           "
S = "${WORKDIR}"

# Ensure Net-SNMP is in the DEPENDS    

DEPENDS += " net-snmp mariadb openssl systemd"

inherit autotools pkgconfig 

do_configure[depends] += "net-snmp:do_populate_sysroot"

do_compile() {
   # Obtain the necessary cflags and libs using net-snmp-config

   NET_SNMP_CFLAGS=$(net-snmp-config --cflags)
   NET_SNMP_LIBS=$(net-snmp-config --libs)

   # Use these flags in the compilation process

   ${CC} ${CFLAGS} -I${NET_SNMP_CFLAGS} -I${STAGING_INCDIR}/mysql -I${STAGING_INCDIR}/openssl -fPIC -shared -g -O0 -o output8ch.so ${S}/output8ch.c ${NET_SNMP_LIBS} -L${STAGING_LIBDIR} -lz -lmysqlclient
   ${CC} ${CFLAGS} -I${NET_SNMP_CFLAGS} -I${STAGING_INCDIR}/mysql -I${STAGING_INCDIR}/openssl -fPIC -g -O0 -o trap_receiver ${S}/trap_receiver.c ${NET_SNMP_LIBS} -L${STAGING_LIBDIR} -lz -lmysqlclient

}

do_install (){
        install -d ${D}${libdir}
        install -m 0755 ${B}/output8ch.so ${D}${libdir}/output8ch.so
        
        install -d ${D}${bindir}
        install -m 0755 trap_receiver ${D}${bindir}/trap_receiver
        
        install -d ${D}${sysconfdir}/snmp
        install -m 0655 ${S}/snmpd.conf ${D}${sysconfdir}/snmp/snmpd.conf
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/trap_receiver.service  ${D}${systemd_system_unitdir}
}

#do_install () {
# :
#}

#FILES:${PN} += { }

#INSANE_SKIP:${PN} += "ldflags file-rdeps"
#INSANE_SKIP:${PN} += "file-rdeps"

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "trap_receiver.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${libdir}/output8ch.so \
             ${bindir}/trap_receiver \
             {sysconfdir}/snmp/snmpd.conf \
             ${systemd_system_unitdir}/trap_receiver.service \
             " 
             
       

RDEPENDS:${PN} = " "
