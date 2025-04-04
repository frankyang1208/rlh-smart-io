SUMMARY = "RLH Output Connection Application"
DESCRIPTION = "RLH Output Connection Application, it will connect to the Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
            file://rlh-pairing-output.c \
            file://rlh-pairing-output.h \
            file://GenericTypeDefs.h \
            file://rlh-pairing-output.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
  
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o rlh-pairing-output.o ${S}/rlh-pairing-output.c
   ${CXX} ${LDFLAGS} -o rlh-pairing-output rlh-pairing-output.o ${MYSQL_LIBS}

}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-pairing-output ${D}${bindir}/rlh-pairing-output
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-pairing-output.service  ${D}${systemd_system_unitdir}
}

#do_install () {
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-pairing-output.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

             
FILES:${PN} += " \
             ${bindir}/rlh-pairing-output \
             ${systemd_system_unitdir}/rlh-pairing-output.service \
             "             

RDEPENDS:${PN} = ""
