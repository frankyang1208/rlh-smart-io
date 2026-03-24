SUMMARY = "RLH SMTP Application"
DESCRIPTION = "RLH SMTP Application, it will send out email(s) if email_"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

LICENSE = "CLOSED"
         
SRC_URI = " \
            file://rlh-mqtt-subcriber-publisher.py \
            file://rlh-mqtt-subcriber-publisher.service \
          "

S = "${WORKDIR}"

inherit systemd


do_install (){
        install -d ${D}${bindir}
        install -m 0755 rlh-mqtt-subcriber-publisher.py ${D}${bindir}/rlh-mqtt-subcriber-publisher.py

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/rlh-mqtt-subcriber-publisher.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_SERVICE:${PN} = "rlh-mqtt-subcriber-publisher.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

FILES:${PN} += " \
             ${bindir}/rlh-mqtt-subcriber-publisher.py \
             ${systemd_system_unitdir}/rlh-mqtt-subcriber-publisher.service \
             "             

RDEPENDS:${PN} = "python3-core"
