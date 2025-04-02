SUMMARY = "RLH SMTP Application"
DESCRIPTION = "RLH SMTP Application, it will send out email(s) if email_"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

         
SRC_URI = " \
            file://rlh-mqtt-sub.py \
            file://rlh-mqtt-sub.service \
          "

S = "${WORKDIR}"

inherit systemd


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-mqtt-sub.py ${D}${bindir}/rlh-mqtt-sub.py

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-mqtt-sub.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_SERVICE:${PN} = "rlh-mqtt-sub.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${bindir}/rlh-mqtt-sub.py \
             ${systemd_system_unitdir}/rlh-mqtt-sub.service \
             "             

RDEPENDS:${PN} = "python3-core"
