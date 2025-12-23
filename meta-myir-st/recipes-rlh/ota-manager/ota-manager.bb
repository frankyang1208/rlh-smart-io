SUMMARY = "OTA rollback manager (extlinux A/B)"
LICENSE = "CLOSED"

SRC_URI = " \
    file://ota-rollback-check.sh \
    file://ota-mark-success.sh \
    file://ota-rollback.service \
    file://ota-mark-success.service \
    file://validate-rootfs.sh \
    file://dd-upgrade.sh \
    file://switch-boot-partition.sh \
"

S = "${WORKDIR}"

inherit systemd

SYSTEMD_SERVICE:${PN} = "ota-rollback.service ota-mark-success.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${S}/ota-rollback-check.sh ${D}${bindir}/
    install -m 0755 ${S}/ota-mark-success.sh ${D}${bindir}/
    install -m 0755 ${S}/validate-rootfs.sh ${D}${bindir}/validate-rootfs.sh
    install -m 0755 ${S}/dd-upgrade.sh ${D}${bindir}/dd-upgrade.sh
    install -m 0755 ${S}/switch-boot-partition.sh ${D}${bindir}/switch-boot-partition.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/ota-rollback.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${WORKDIR}/ota-mark-success.service ${D}${systemd_system_unitdir}/
}


FILES:${PN} += " \
             ${bindir}/ota-rollback-check.sh \
             ${bindir}/ota-mark-success.sh \
             ${bindir}/validate-rootfs.sh \
             ${bindir}/dd-upgrade.sh \
             ${bindir}/switch-boot-partition.sh \
             ${systemd_system_unitdir}/ota-rollback.service \
             ${systemd_system_unitdir}/ota-mark-success.service \
             " 
             
RDEPENDS:${PN} = "bash"             