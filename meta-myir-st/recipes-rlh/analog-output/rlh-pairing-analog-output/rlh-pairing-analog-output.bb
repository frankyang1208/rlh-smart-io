SUMMARY = "RLH Analog Output Pairing Application"
DESCRIPTION = "RLH Analog Output Pairing Application, it will connect to the Analog Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"

SRC_URI = " \
            file://rlh-pairing-analog-output.cpp \
            file://rlh-pairing-analog-output.h \
            file://rlh-pairing-analog-output.service \
          "

DEPENDS += " mariadb openssl nlohmann-json exprtk"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

# Optimize for size and strip debug symbols
TARGET_CC_ARCH += "${LDFLAGS}"
CXXFLAGS += "-Os -g0 -flto -ffunction-sections -fdata-sections -fvisibility=hidden -fvisibility-inlines-hidden"
LDFLAGS += "-Wl,--gc-sections -Wl,--strip-all -flto"

# Disable ExprTk features to reduce size
CXXFLAGS += "-Dexprtk_disable_enhanced_features -Dexprtk_disable_rtl_io -Dexprtk_disable_rtl_vecops -Dexprtk_disable_rtl_string"

do_compile() {
    # Get MySQL flags
    MYSQL_CFLAGS=`mysql_config --cflags`
    MYSQL_LIBS=`mysql_config --libs`
    
    # Compile with size optimization
    ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} \
        -Wall -Wextra -Wpedantic \
        -c -o rlh-pairing-analog-output.o ${S}/rlh-pairing-analog-output.cpp
    
    # Link with size optimizations
    ${CXX} ${LDFLAGS} \
        -o rlh-pairing-analog-output \
        rlh-pairing-analog-output.o \
        ${MYSQL_LIBS}
}

# do_install (){
#         install -d ${D}${bindir}
#         install -m 0755 rlh-pairing-analog-output ${D}${bindir}/rlh-pairing-analog-output
#         
#         install -d ${D}${systemd_system_unitdir}
#         install -m 0644 ${S}/rlh-pairing-analog-output.service  ${D}${systemd_system_unitdir}
# }
# 
# SYSTEMD_PACKAGES = "${PN}"
# INITSCRIPT_PACKAGES = "${PN}"
# SYSTEMD_SERVICE:${PN} = "rlh-pairing-analog-output.service"
# SYSTEMD_AUTO_ENABLE:${PN} = "enable"
#            
# FILES:${PN} += " \
#              ${bindir}/rlh-pairing-analog-output \
#              ${systemd_system_unitdir}/rlh-pairing-analog-output.service \
#              "             
# 
# RDEPENDS:${PN} = ""


do_install () {

}



