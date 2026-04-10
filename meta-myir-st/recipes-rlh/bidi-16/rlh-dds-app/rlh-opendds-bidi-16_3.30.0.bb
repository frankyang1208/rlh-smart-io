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

# No Git anymore; using local files
SRC_URI = "\
    file://Messenger \
    file://readme.md \
"

# Point to local source
S = "${WORKDIR}/Messenger"

inherit cmake

EXTRA_OECMAKE += "\
    -DCMAKE_PREFIX_PATH=${WORKDIR}/recipe-sysroot/usr/ \
"

do_install() {
    install -d ${D}${bindir}/${BPN}
    install -m 0755 publisher ${D}${bindir}/${BPN}
    install -m 0755 subscriber ${D}${bindir}/${BPN}
    install -m 0644 rtps.ini ${D}${bindir}/${BPN}

    # Install README if it exists
    # if [ -f "${WORKDIR}/readme.md" ]; then
    #     install -m 0644 ${WORKDIR}/readme.md ${D}${bindir}/${BPN}
    # else
    #     bbwarn "readme.md not found, skipping installation"
    # fi
}

RDEPENDS:${PN} += "opendds"

INSANE_SKIP:${PN}-src += "buildpaths"