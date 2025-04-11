FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://sudoers"

do_install:append() {
    install -m 0440 ${WORKDIR}/sudoers ${D}${sysconfdir}/sudoers
}

pkg_postinst_ontarget:${PN}() {
    chown -R root:root /etc/sudoers
}
