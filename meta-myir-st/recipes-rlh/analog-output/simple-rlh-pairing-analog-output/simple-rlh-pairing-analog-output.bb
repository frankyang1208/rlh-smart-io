SUMMARY = "RLH Analog Output Pairing Application"
DESCRIPTION = "RLH Analog Output Pairing Application, it will connect to the Analog Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"

SRC_URI = " \
            file://rlh-pairing-analog-output.c \
            file://rlh-pairing-analog-output.h \
            file://rlh-pairing-analog-output.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
  
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o rlh-pairing-analog-output.o ${S}/rlh-pairing-analog-output.c
   ${CXX} ${LDFLAGS} -o rlh-pairing-analog-output rlh-pairing-analog-output.o ${MYSQL_LIBS}

}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-pairing-analog-output ${D}${bindir}/rlh-pairing-analog-output
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-pairing-analog-output.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-pairing-analog-output.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"
           
FILES:${PN} += " \
             ${bindir}/rlh-pairing-analog-output \
             ${systemd_system_unitdir}/rlh-pairing-analog-output.service \
             "             

RDEPENDS:${PN} = ""


# do_install () {
# 
# }

