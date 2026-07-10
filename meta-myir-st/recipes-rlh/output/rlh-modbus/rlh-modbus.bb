SUMMARY = "RLH Modbus Application"
DESCRIPTION = "An application that communicates using the Modbus protocol via libmodbus"

# LICENSE = "MIT"
# LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
LICENSE = "CLOSED"

SRC_URI = " \
            file://modbus-server.c \
            file://modbus.service \
          "

DEPENDS += "libmodbus mariadb"


S = "${WORKDIR}"

inherit autotools pkgconfig update-rc.d systemd

#inherit autotools pkgconfig

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
    # Use these flags in the compilation process

    ${CXX} ${CXXFLAGS} -I${STAGING_INCDIR}/modbus -I${STAGING_INCDIR}/mysql -o modbus-server ${S}/modbus-server.c -lmodbus -L${STAGING_LIBDIR} -lz -lmysqlclient

}


do_install() {
    install -d ${D}${bindir}
    install -m 0755 modbus-server ${D}${bindir}/modbus-server
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/modbus.service  ${D}${systemd_system_unitdir}
}

#do_install() {
#
#}

# FILES:{PN} = ""

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "modbus.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"


FILES:${PN} += " \
             ${bindir}/modbus-server \
             ${systemd_system_unitdir}/modbus.service \
             " 

RDEPENDS:${PN} = ""
