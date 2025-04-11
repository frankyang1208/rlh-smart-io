SUMMARY = "RLH Input Connection Application"
DESCRIPTION = "RLH Input Connection Application, it will connect to the Output device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more output"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"


SRC_URI = " \
            file://rlh-pairing-input.c \
            file://rlh-pairing-input.h \
            file://GenericTypeDefs.h \
            file://rlh-pairing-input.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd
#inherit autotools pkgconfig

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} -O3 ${MYSQL_CFLAGS} -c -o rlh-pairing-input.o ${S}/rlh-pairing-input.c
   ${CXX} ${LDFLAGS} -o rlh-pairing-input rlh-pairing-input.o ${MYSQL_LIBS}

}

do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-pairing-input ${D}${bindir}/rlh-pairing-input
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-pairing-input.service  ${D}${systemd_system_unitdir}
}

#do_install (){
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-pairing-input.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${bindir}/rlh-pairing-input \
             ${systemd_system_unitdir}/rlh-pairing-input.service \
             "             

RDEPENDS:${PN} = ""
