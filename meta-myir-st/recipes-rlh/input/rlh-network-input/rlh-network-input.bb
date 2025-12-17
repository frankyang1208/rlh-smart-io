SUMMARY = "Using Systemd-network to set static ip"

DESCRIPTION = "Using Systemd-network to set static ip"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
PV = "0.1"
PR = "v1"

SRC_URI = " \
        file://licenses/GPL-2 \
        file://10-eth0.network  \
	    file://10-eth1.network  \
        file://10-optimize.network \
        file://hostname  \
        file://hosts  \
        file://wpa_supplicant-eth0.service \
        file://wpa_supplicant-eth1.service  \
        file://rc.local \
        file://check-8021x-status.py \
        file://smart_db.sql \
        file://init-mac.service \
        file://init-mac.sh \
        file://validate-rootfs.sh \
        file://dd-upgrade.sh \
        file://switch-boot-partition.sh \
        file://disable-network-wait.service \
        file://disable-boot-services.service \
        "          
S = "${WORKDIR}"

inherit systemd

do_install (){
    install -d ${D}/etc
    install -m 0655 ${S}/hostname ${D}/etc/
    install -m 0655 ${S}/hosts ${D}/etc/
    install -m 0655 ${S}/rc.local ${D}/etc/
    install -m 0655 ${S}/smart_db.sql ${D}/etc/
    
    install -d ${D}/etc/systemd/network
    install -m 0655 ${S}/10-eth0.network ${D}/etc/systemd/network/
    install -m 0655 ${S}/10-eth1.network ${D}/etc/systemd/network/
    install -m 0655 ${S}/10-optimize.network ${D}/etc/systemd/network/
    
    install -d ${D}${bindir}
    install -m 0755 ${S}/check-8021x-status.py ${D}${bindir}/check-8021x-status.py
    install -m 0755 ${S}/init-mac.sh ${D}${bindir}/init-mac.sh
    install -m 0755 ${S}/validate-rootfs.sh ${D}${bindir}/validate-rootfs.sh
    install -m 0755 ${S}/dd-upgrade.sh ${D}${bindir}/dd-upgrade.sh
    install -m 0755 ${S}/switch-boot-partition.sh ${D}${bindir}/switch-boot-partition.sh
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/wpa_supplicant-eth0.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${S}/wpa_supplicant-eth1.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${S}/disable-network-wait.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${S}/disable-boot-services.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${S}/init-mac.service ${D}${systemd_system_unitdir}/
    
    install -d ${D}/etc/wpa_supplicant/
    
    #install -d ${D}/etc/radiusclient/
    #install -m 0644 ${S}/radiusclient.conf ${D}/etc/radiusclient/
    #install -m 0644 ${S}/servers ${D}/etc/radiusclient/
    
    # Create tmpfiles.d configuration to handle /var/log/radiusclient
    install -d ${D}${sysconfdir}/tmpfiles.d
    #echo "d /var/log/radiusclient 0755 root root -" > ${D}${sysconfdir}/tmpfiles.d/radiusclient.conf
    #echo "f /var/log/radiusclient/radiusclient.log 0644 root root -" >> ${D}${sysconfdir}/tmpfiles.d/radiusclient.conf
    
    # Create tmpfiles.d configuration to handle /var/log/wpa_supplicant
    echo "d /var/log/wpa_supplicant 0755 root root -" > ${D}${sysconfdir}/tmpfiles.d/wpa_supplicant.conf
    echo "f /var/log/wpa_supplicant/wpa_supplicant.log 0644 root root -" >> ${D}${sysconfdir}/tmpfiles.d/wpa_supplicant.conf
}

SYSTEMD_SERVICE:${PN} = "init-mac.service disable-network-wait.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             /etc/hostname  \
             /etc/hosts  \
             /etc/rc.local  \
             /etc/smart_db.sql  \
             /etc/wpa_supplicant/  \
             /etc/systemd/network/10-eth0.network \
             /etc/systemd/network/10-eth1.network \
             /etc/systemd/network/10-optimize.network \
             ${bindir}/check-8021x-status.py \
             ${bindir}/init-mac.sh \
             ${bindir}/validate-rootfs.sh \
             ${bindir}/dd-upgrade.sh \
             ${bindir}/switch-boot-partition.sh \
             ${systemd_system_unitdir}/wpa_supplicant-eth0.service \
             ${systemd_system_unitdir}/wpa_supplicant-eth1.service \
             ${systemd_system_unitdir}/disable-network-wait.service \
             ${systemd_system_unitdir}/disable-boot-services.service \
             ${systemd_system_unitdir}/init-mac.service \
             ${sysconfdir}/tmpfiles.d/wpa_supplicant.conf \
             "              
             
INSANE_SKIP:${PN} += "file-rdeps"
RDEPENDS:${PN} = ""

pkg_postinst:${PN}() {
    if [ -n "$D" ]; then
        # We are in the image build sysroot, do nothing
        exit 0
    fi

    # On target, enable and start init-mac.service at first boot
    systemctl enable init-mac.service || true
    systemctl start init-mac.service || true
}

