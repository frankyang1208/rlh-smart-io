#We need implement application on DNP3_EXAMPLES/outstation  

SUMMARY = "An open source library for DNP3"
HOMEPAGE = "http://dnp3.github.io/"
SECTION = "libs"
DEPENDS = "boost asio mariadb libtool"
LICENSE="Apache-2.0"

# SRCREV = "${AUTOREV}"
# SRC_URI = "https://github.com/dnp3/opendnp3.git"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = " \
          file://opendnp3  \
          file://opendnp3-outstation.service \
          "

S = "${WORKDIR}/opendnp3"

inherit cmake update-rc.d systemd

EXTRA_OECMAKE += "-DDNP3_EXAMPLES=ON"

do_install() {
    # Create necessary directories
    install -d ${D}${libdir}

    # Build the library and install it into the appropriate directory
    # install -m 0755 ${B}/cpp/lib/libopendnp3.so ${D}${libdir}/libopendnp3.so.${PV}
    install -m 0755 ${B}/cpp/lib/libopendnp3.so.3.1.2 ${D}${libdir}/libopendnp3.so.3.1.2
    
    # Create a symlink for the .so file
    ln -sf libopendnp3.so.3.1.2 ${D}${libdir}/libopendnp3.so.3
    ln -sf libopendnp3.so.3  ${D}${libdir}/libopendnp3.so
    
    install -d ${D}${bindir}
    install -m 0755 ${B}/cpp/examples/outstation/opendnp3-outstation ${D}${bindir}/opendnp3-outstation
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/opendnp3-outstation.service  ${D}${systemd_system_unitdir}
}

#The below is for debug
#do_install() {
#    # Create necessary directories
#    install -d ${D}${libdir}
#
#    # Build the library and install it into the appropriate directory
#    # install -m 0755 ${B}/cpp/lib/libopendnp3.so ${D}${libdir}/libopendnp3.so.${PV}
#    install -m 0755 ${B}/cpp/lib/libopendnp3.so.3.1.2 ${D}${libdir}/libopendnp3.so.3.1.2
#    
#    # Create a symlink for the .so file
#    ln -sf libopendnp3.so.3.1.2 ${D}${libdir}/libopendnp3.so.3
#    ln -sf libopendnp3.so.3.1.2 ${D}${libdir}/libopendnp3.so
#    
#   # install -d ${D}${bindir}
#   # install -m 0755 ${B}/cpp/examples/outstation/opendnp3-outstation ${D}${bindir}/opendnp3-outstation
#    
#   # install -d ${D}${systemd_system_unitdir}
#   # install -m 0644 ${WORKDIR}/opendnp3-outstation.service  ${D}${systemd_system_unitdir}
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "opendnp3-outstation.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

PACKAGES = "${PN}-dbg ${PN}-dev ${PN}"

# Specify files for each package
FILES_${PN}-dev = " \
                   ${includedir} \
                   ${libdir}/libopendnp3.so.3.1.2 \
                   ${libdir}/libopendnp3.so.3 \
                   ${libdir}/libopendnp3.so \
                   ${bindir}/opendnp3-outstation \
                   ${systemd_system_unitdir}/opendnp3-outstation.service \
                   "

FILES_${PN}-dbg += "${libdir}/.debug"


#FILES:${PN} += " \
#                 ${libdir}/libopendnp3.so.3.1.2  \
#                 ${libdir}/libopendnp3.so.3  \
#                 ${libdir}/libopendnp3.so  \
#                 ${bindir}/opendnp3-outstation \
#                 ${systemd_system_unitdir}/opendnp3-outstation.service \
#                 "  
               
RDEPENDS:${PN} = ""




