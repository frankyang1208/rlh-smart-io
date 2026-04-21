SUMMARY = "RLH OpenDDS Bidi-16 publisher & subscriber"
DESCRIPTION = "RLH OpenDDS Bidi-16 publisher & subscriber"
#LICENSE = "OpenDDS"
#LIC_FILES_CHKSUM = "file://README.md;md5=3c38eddba8f9be09c2acc10026ca0ee1"

LICENSE = "CLOSED"

DEPENDS = "\
    opendds \
    opendds-native \
    mariadb \
"

DEPENDS += "xerces-c openssl"

# No Git anymore; using local files
SRC_URI = "\
    file://Messenger \
    file://readme.md \
"

# Point to local source
S = "${WORKDIR}/Messenger"

inherit cmake systemd pkgconfig

EXTRA_OECMAKE += "\
    -DCMAKE_PREFIX_PATH=${WORKDIR}/recipe-sysroot/usr/ \
    -DCMAKE_BUILD_TYPE=Release \
    -DOPENDDS_SECURITY=ON \
    -DOPENDDS_RTPS=ON \
"

do_install() {
    install -d ${D}${bindir}/${BPN}
    install -m 0755 publisher ${D}${bindir}/${BPN}
    install -m 0755 subscriber ${D}${bindir}/${BPN}
    install -m 0644 ${S}/rtps.ini ${D}${bindir}/${BPN}
    install -m 0644 ${S}/sub-rtps-secure.ini ${D}${bindir}/${BPN}
    install -m 0644 ${S}/pub-rtps-secure.ini ${D}${bindir}/${BPN}
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-dds-publisher.service  ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-dds-subscriber.service  ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-dds-publisher-secure.service  ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-dds-subscriber-secure.service  ${D}${systemd_system_unitdir}
}

# Runtime dependencies - opendds must have been built with security
RDEPENDS:${PN} += "opendds openssl"

INSANE_SKIP:${PN}-src += "buildpaths"

FILES:${PN} += " \
    ${systemd_system_unitdir}/rlh-dds-publisher.service \
    ${systemd_system_unitdir}/rlh-dds-subscriber.service \
    ${systemd_system_unitdir}/rlh-dds-publisher-secure.service \
    ${systemd_system_unitdir}/rlh-dds-subscriber-secure.service \
"