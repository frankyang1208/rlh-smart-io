SUMMARY = "RLH Checking 8021x Status Application"
DESCRIPTION = "RLH Checking 8021x Status Application"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

         
SRC_URI = " \
            file://check-8021x-status.py \
            file://rlh-8021x-status.service \
          "

S = "${WORKDIR}"

inherit systemd


do_install (){
        install -d ${D}${bindir}
        install -m 0777 check-8021x-status.py ${D}${bindir}/check-8021x-status.py

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-8021x-status.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_SERVICE:${PN} = "rlh-8021x-status.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/check-8021x-status.py \
             ${systemd_system_unitdir}/rlh-8021x-status.service \
             "             

RDEPENDS:${PN} = "python3-core"
