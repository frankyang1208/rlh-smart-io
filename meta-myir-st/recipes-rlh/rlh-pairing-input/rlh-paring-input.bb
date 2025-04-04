SUMMARY = "RLH Input Connection Application"
DESCRIPTION = "RLH Input Connection Application, it will connect to the Output device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more output"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"


SRC_URI = " \
            file://rlh-paring-input.c \
            file://rlh-paring-input.h \
            file://GenericTypeDefs.h \
            file://rlh-paring-input.service \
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
   ${CXX} ${CXXFLAGS} -O3 ${MYSQL_CFLAGS} -c -o rlh-paring-input.o ${S}/rlh-paring-input.c
   ${CXX} ${LDFLAGS} -o rlh-paring-input rlh-paring-input.o ${MYSQL_LIBS}

}

do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-paring-input ${D}${bindir}/rlh-paring-input
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-paring-input.service  ${D}${systemd_system_unitdir}
}

#do_install (){
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-paring-input.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${bindir}/rlh-paring-input \
             ${systemd_system_unitdir}/rlh-paring-input.service \
             "             

RDEPENDS:${PN} = ""
