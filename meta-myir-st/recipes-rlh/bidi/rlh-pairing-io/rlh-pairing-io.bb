SUMMARY = "RLH BIDI Connection Application"
DESCRIPTION = "RLH BIDI Connection Application, it will connect to the Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"

SRC_URI = " \
            file://rlh-pairing-io.c \
            file://rlh-pairing-io.h \
            file://rlh-pairing-io.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
  
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o rlh-pairing-io.o ${S}/rlh-pairing-io.c
   ${CXX} ${LDFLAGS} -o rlh-pairing-io rlh-pairing-io.o ${MYSQL_LIBS}

}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-pairing-io ${D}${bindir}/rlh-pairing-io
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-pairing-io.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-pairing-io.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/rlh-pairing-io \
             ${systemd_system_unitdir}/rlh-pairing-io.service \
             "             

RDEPENDS:${PN} = ""

# do_install () {
# 
# }


