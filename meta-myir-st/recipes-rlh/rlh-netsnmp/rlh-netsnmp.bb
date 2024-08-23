# Recipe created by recipetool
# This is the basis of a recipe and may need further editing in order to be fully functional.
# (Feel free to remove these comments when editing.)

# WARNING: the following LICENSE and LIC_FILES_CHKSUM values are best guesses - it is
# your responsibility to verify that the values are complete and correct.

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# No information for SRC_URI yet (only an external source tree was specified)

SRC_URI = " \
           file://input8ch.c  \
           file://input8ch.h  \
           file://snmpd.conf  \
           file://snmptrapd.conf  \
           "
S = "${WORKDIR}"

# Ensure Net-SNMP is in the DEPENDS    

DEPENDS += " net-snmp mariadb openssl"

inherit autotools pkgconfig 

do_configure[depends] += "net-snmp:do_populate_sysroot"

do_compile() {
   # Obtain the necessary cflags and libs using net-snmp-config

   NET_SNMP_CFLAGS=$(net-snmp-config --cflags)
   NET_SNMP_LIBS=$(net-snmp-config --libs)

   # Use these flags in the compilation process

   ${CC} ${CFLAGS} -I${NET_SNMP_CFLAGS} -I${STAGING_INCDIR}/mysql -I${STAGING_INCDIR}/openssl -fPIC -shared -g -O0 -o input8ch.so ${S}/input8ch.c ${NET_SNMP_LIBS} -L${STAGING_LIBDIR} -lz -lmysqlclient
}

do_install (){
        install -d ${D}${libdir}
        install -m 0755 ${B}/input8ch.so ${D}${libdir}/input8ch.so
        
        install -d ${D}${sysconfdir}/snmp
        install -m 0655 ${S}/snmpd.conf ${D}${sysconfdir}/snmp/snmpd.conf
        install -m 0655 ${S}/snmptrapd.conf ${D}${sysconfdir}/snmp/snmptrapd.conf
}

#do_install () {
# :
#}

#FILES:${PN} += { }

#INSANE_SKIP:${PN} += "ldflags file-rdeps"
#INSANE_SKIP:${PN} += "file-rdeps"

FILES:${PN} += " \
             ${libdir}/input8ch.so \
             {sysconfdir}/snmp/snmpd.conf \
             {sysconfdir}/snmp/snmptrapd.conf \
             " 

RDEPENDS:${PN} = " "
