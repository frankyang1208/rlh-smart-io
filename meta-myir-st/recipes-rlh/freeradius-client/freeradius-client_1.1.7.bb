DESCRIPTION = "FreeRADIUS Client library and tools"
HOMEPAGE = "https://github.com/FreeRADIUS/freeradius-client"
LICENSE="Apache-2.0"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10"

SRC_URI = "git://github.com/FreeRADIUS/freeradius-client.git;branch=master;protocol=https"
SRCREV = "79d92afb6baca62b7c27bf938034cf212459cf4d" 
# Check for the latest release or valid commit hash
#SRC_URI[sha256sum] = "1234567890"  # Make sure to calculate the hash if needed

S = "${WORKDIR}/git"

DEPENDS = "openssl nettle"
DEPENDS += "pkgconfig"

inherit autotools

#EXTRA_OECONF = "--with-openssl=${STAGING_EXECPREFIXDIR} \
#               --sysconfdir=/etc/radiusclient"
               
#EXTRA_OECONF = "--with-openssl=${STAGING_EXECPREFIXDIR} \
#               --sysconfdir=/etc/radiusclient"               

do_install() {
    oe_runmake install DESTDIR=${D}
}

FILES_${PN} = "${bindir}/* ${libdir}/* ${sysconfdir}/radiusclient/*"
FILES_${PN}-dev = "${includedir} ${libdir}/*.so"
FILES_${PN}-dbg += "${libdir}/.debug"

RDEPENDS_${PN} = "openssl"

