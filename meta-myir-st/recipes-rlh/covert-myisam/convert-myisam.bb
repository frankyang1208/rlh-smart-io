SUMMARY = "Convert MyISAM tables to InnoDB"
DESCRIPTION = "Convert MyISAM tables to InnoDB"

LICENSE = "CLOSED"
       
SRC_URI = " \
            file://convert-myisam.sh \
            file://convert-myisam.service \
          "

S = "${WORKDIR}"

inherit systemd


do_install (){
        install -d ${D}${bindir}
        install -m 0755 convert-myisam.sh ${D}${bindir}/convert-myisam.sh

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/convert-myisam.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_SERVICE:${PN} = "convert-myisam.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/convert-myisam.sh \
             ${systemd_system_unitdir}/convert-myisam.service \
             "             

RDEPENDS:${PN} = "bash"
