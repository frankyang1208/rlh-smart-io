SUMMARY = "RLH Input Connection Application"
DESCRIPTION = "RLH Input Connection Application, it will connect to the Output device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more output"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"


SRC_URI = " \
            file://rlh-pairing-analog-input.cpp \
            file://rlh-pairing-analog-input.h \
            file://rlh-pairing-analog-input.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd
# inherit autotools pkgconfig

# TARGET_CC_ARCH += "${LDFLAGS}"

# Optimize for size and strip debug symbols
TARGET_CC_ARCH += "${LDFLAGS}"
CXXFLAGS += "-Os -g0 -flto -ffunction-sections -fdata-sections -fvisibility=hidden -fvisibility-inlines-hidden"
LDFLAGS += "-Wl,--gc-sections -Wl,-flto"

do_compile() {
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} -O3 ${MYSQL_CFLAGS} -c -o rlh-pairing-analog-input.o ${S}/rlh-pairing-analog-input.cpp
   ${CXX} ${LDFLAGS} -o rlh-pairing-analog-input rlh-pairing-analog-input.o ${MYSQL_LIBS}

}

do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-pairing-analog-input ${D}${bindir}/rlh-pairing-analog-input
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-pairing-analog-input.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-pairing-analog-input.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/rlh-pairing-analog-input \
             ${systemd_system_unitdir}/rlh-pairing-analog-input.service \
             "             

RDEPENDS:${PN} = ""

# do_install (){
# 
# }