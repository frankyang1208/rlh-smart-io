# Recipe created by recipetool
# This is the basis of a recipe and may need further editing in order to be fully functional.
# (Feel free to remove these comments when editing.)

# WARNING: the following LICENSE and LIC_FILES_CHKSUM values are best guesses - it is
# your responsibility to verify that the values are complete and correct.

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# No information for SRC_URI yet (only an external source tree was specified)

SRC_URI = " \
           file://dnpv3.cpp  \
           file://dnpv3.h  \
           file://GenericTypeDefs.h \
           file://dnpv3.service \
           "

S = "${WORKDIR}"

DEPENDS += " mariadb systemd"

inherit update-rc.d systemd

#INSANE_SKIP:${PN} += "ldflags"
TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
   #Obtain nessary CFLAGS and LDFLAGS for mariadb
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`

   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o dnpd.o ${S}/dnpv3.cpp
   ${CXX} ${LDFLAGS} -o dnpd dnpd.o ${MYSQL_LIBS}
}

#INSANE_SKIP:${PN} = "file-rdeps"

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "dnpv3.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install (){
        install -d ${D}/usr/bin
        install -m 0755 dnpd ${D}/usr/bin/
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${WORKDIR}/dnpv3.service  ${D}${systemd_system_unitdir}
}


FILES:${PN} += " \
             /usr/bin/dnpd \
             ${systemd_system_unitdir}/dnpv3.service \
             " 

RDEPENDS:${PN} = " "
