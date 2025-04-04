SUMMARY = "RLH SMTP Application"
DESCRIPTION = "RLH SMTP Application, it will send out email(s) if email_"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

         
SRC_URI = " \
            file://rlh-smtp.py \
            file://rlh-smtp.service \
          "

S = "${WORKDIR}"

inherit systemd


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-smtp.py ${D}${bindir}/rlh-smtp.py

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-smtp.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_SERVICE:${PN} = "rlh-smtp.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${bindir}/rlh-smtp.py \
             ${systemd_system_unitdir}/rlh-smtp.service \
             "             

RDEPENDS:${PN} = "python3-core"
