SUMMARY = "Using Systemd-network to set static ip"

DESCRIPTION = "Using Systemd-network to set static ip"
LICENSE = "GPLv2"
LIC_FILES_CHKSUM = "file://licenses/GPL-2;md5=94d55d512a9ba36caa9b7df079bae19f"
PV = "0.1"
PR = "v1"


SRC_URI = " \
           file://licenses/GPL-2 \
	   file://10-eth0.network  \
	   file://10-eth1.network  \
           file://hostname  \
           file://hosts  \
          "
          
S = "${WORKDIR}"

do_install (){
        install -d ${D}/etc
        install -m 0655 ${S}/hostname ${D}/etc/
        install -m 0655 ${S}/hosts ${D}/etc/
        install -d ${D}/etc/systemd/network
        install -m 0655 ${S}/10-eth0.network ${D}/etc/systemd/network/
        install -m 0655 ${S}/10-eth1.network ${D}/etc/systemd/network/
}

FILES:${PN} += " \
             /etc/hostname  \
             /etc/hosts  \
             /etc/systemd/network/10-eth0.network \
             /etc/systemd/network/10-eth1.network \
             " 

RDEPENDS:${PN} = ""

