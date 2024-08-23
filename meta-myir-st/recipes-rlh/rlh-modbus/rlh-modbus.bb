SUMMARY = "RLH Modbus Application"
DESCRIPTION = "An application that communicates using the Modbus protocol via libmodbus"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
            file://random-test-server.c \
            file://modbus.service \
          "

DEPENDS += "libmodbus mariadb"

S = "${WORKDIR}"

inherit autotools pkgconfig update-rc.d systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
    # Use these flags in the compilation process

    ${CC} ${CFLAGS} -I${STAGING_INCDIR}/modbus -o modbus-test-server ${S}/random-test-server.c -lmodbus
}


do_install() {
    install -d ${D}${bindir}
    install -m 0755 modbus-test-server ${D}${bindir}/modbus-test-server
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/modbus.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "modbus.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"


FILES:${PN} += " \
             ${bindir}/modbus-test-server \
             ${systemd_system_unitdir}/modbus.service \
             " 

RDEPENDS:${PN} = ""
