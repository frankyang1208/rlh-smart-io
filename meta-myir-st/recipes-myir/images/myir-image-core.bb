SUMMARY = "OpenSTLinux core image."
LICENSE = "Proprietary"

# include recipes-st/images/myir-image.inc
include ${THISDIR}/myir-image.inc

inherit core-image

IMAGE_LINGUAS = "en-us"

#IMAGE_FEATURES += "\
#    splash              \
#    package-management  \
#    ssh-server-dropbear \
#    "
    
IMAGE_FEATURES += "\
    ssh-server-dropbear \
    "    
    
IMAGE_INSTALL:remove = "v4l-utils gnupg"    
   
#
# INSTALL addons
#
#CORE_IMAGE_EXTRA_INSTALL += " \
#    resize-helper \
#    \
#    packagegroup-framework-core-base    \
#    packagegroup-framework-tools-base   \
#    \
#    ${@bb.utils.contains('COMBINED_FEATURES', 'optee', 'packagegroup-optee-core', '', d)}   \
#    ${@bb.utils.contains('COMBINED_FEATURES', 'optee', 'packagegroup-optee-test', '', d)}   \
#    libmodbus \
#    iperf3 \
#    udev-extraconf \
#    genext2fs \
#    ppp \
#    ecm \
#    check-snpn \
#    camera-demo \
#    lvgl-demo \
#    "
    
CORE_IMAGE_EXTRA_INSTALL += " \
    resize-helper \
    \
    packagegroup-framework-core-base    \
    packagegroup-framework-tools-base   \
    \
    ${@bb.utils.contains('COMBINED_FEATURES', 'optee', 'packagegroup-optee-core', '', d)}   \
    ${@bb.utils.contains('COMBINED_FEATURES', 'optee', 'packagegroup-optee-test', '', d)}   \
    libmodbus \
    udev-extraconf \
    genext2fs \
    "
    
    
# NOTE:
#   packagegroup-st-demo are installed on rootfs to populate the package
#   database.

ROOTFS_POSTPROCESS_COMMAND:append = "install_demo;"
install_demo() {

 # echo "bash eeprom.sh" >> ${IMAGE_ROOTFS}/etc/profile
 
 sed -i 's/myd-yf13x.*/myd-yf13x/g' ${IMAGE_ROOTFS}/etc/hosts
 sed -i 's/myd-yf13x.*/myd-yf13x/g' ${IMAGE_ROOTFS}/etc/hostname
 
 # Disable serial login on /dev/ttySTM0
 #   rm -f ${IMAGE_ROOTFS}/etc/systemd/system/getty.target.wants/serial-getty@ttySTM0.service
 #   ln -sf /dev/null ${IMAGE_ROOTFS}${systemd_system_unitdir}/serial-getty@ttySTM0.service
 
 # Remove unwanted binaries
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-client-test-embedded
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-test-embedded
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-upgrade
    rm -f ${IMAGE_ROOTFS}/usr/bin/resolve_stack_dump
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-test
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-client-test
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-binlog
    rm -f ${IMAGE_ROOTFS}/usr/bin/myisam*
    rm -f ${IMAGE_ROOTFS}/usr/bin/perror
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-slap
    rm -f ${IMAGE_ROOTFS}/usr/bin/myisampack
    rm -f ${IMAGE_ROOTFS}/usr/bin/myisamlog
    rm -f ${IMAGE_ROOTFS}/usr/bin/myisam_ftdump
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-slap
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-show
    rm -f ${IMAGE_ROOTFS}/usr/bin/mariadb-plugin
    rm -f ${IMAGE_ROOTFS}/usr/bin/kermit
    rm -f ${IMAGE_ROOTFS}/usr/bin/strace
    rm -f ${IMAGE_ROOTFS}/usr/bin/btmon
    rm -f ${IMAGE_ROOTFS}/usr/bin/apt-ftparchive
    rm -f ${IMAGE_ROOTFS}/usr/bin/lz4
    rm -f ${IMAGE_ROOTFS}/usr/bin/lsusb.usbutils
    rm -f ${IMAGE_ROOTFS}/usr/bin/2to3
    rm -f ${IMAGE_ROOTFS}/usr/bin/2to3-3.10
    rm -f ${IMAGE_ROOTFS}/usr/bin/amdgpu_stress
    rm -f ${IMAGE_ROOTFS}/usr/bin/etnaviv_*
    rm -f ${IMAGE_ROOTFS}/usr/bin/dvb-*
    rm -f ${IMAGE_ROOTFS}/usr/bin/v4l2-*
    rm -f ${IMAGE_ROOTFS}/usr/bin/can*
    rm -f ${IMAGE_ROOTFS}/usr/bin/bluemoon
    rm -f ${IMAGE_ROOTFS}/usr/bin/btattach
    rm -f ${IMAGE_ROOTFS}/usr/bin/rpc*
    rm -f ${IMAGE_ROOTFS}/usr/bin/telnet, tftp
    rm -f ${IMAGE_ROOTFS}/usr/bin/nettle-*
    rm -f ${IMAGE_ROOTFS}/usr/bin/rpc*
    rm -f ${IMAGE_ROOTFS}/usr/bin/write
    rm -f ${IMAGE_ROOTFS}/usr/bin/mesg
    rm -f ${IMAGE_ROOTFS}/usr/bin/smbencrypt
    rm -f ${IMAGE_ROOTFS}/usr/bin/evtest
    rm -f ${IMAGE_ROOTFS}/usr/bin/kms-*
    rm -f ${IMAGE_ROOTFS}/usr/bin/memtester
    rm -f ${IMAGE_ROOTFS}/usr/bin/unicode_start
    rm -f ${IMAGE_ROOTFS}/usr/bin/unicode_stop
    rm -f ${IMAGE_ROOTFS}/usr/bin/loadkeys
    rm -f ${IMAGE_ROOTFS}/usr/bin/setfont
    rm -f ${IMAGE_ROOTFS}/usr/share/pci.ids.gz
    rm -rf ${IMAGE_ROOTFS}/usr/share/mysql/*
    rm -rf ${IMAGE_ROOTFS}/usr/share/ca-certificates/*
    rm -rf ${IMAGE_ROOTFS}/usr/share/factory/*
    rm -rf ${IMAGE_ROOTFS}/usr/share/gnupg/*
    rm -rf ${IMAGE_ROOTFS}/usr/share/keymaps/*
}

# ROOTFS_POSTPROCESS_COMMAND:append = " trim_snmp_client; remove_debug_bt_binaries; trim_opendds;"

ROOTFS_POSTPROCESS_COMMAND:append = " trim_snmp_client; remove_debug_bt_binaries;"


trim_snmp_client() {
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmpget
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmpwalk
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmpbulkwalk
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmptranslate
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmptable
    rm -f ${IMAGE_ROOTFS}/usr/bin/snmptest
}


remove_debug_bt_binaries() {
    echo "Removing debug/test and Bluetooth binaries..."

    # Bluetooth tools
    rm -f ${IMAGE_ROOTFS}/usr/bin/bluetoothctl
    rm -f ${IMAGE_ROOTFS}/usr/bin/hcitool
    rm -f ${IMAGE_ROOTFS}/usr/bin/hciconfig
    rm -f ${IMAGE_ROOTFS}/usr/bin/rfcomm
    rm -f ${IMAGE_ROOTFS}/usr/bin/l2ping

    # Debug/test binaries
    rm -f ${IMAGE_ROOTFS}/usr/bin/rctest
    rm -f ${IMAGE_ROOTFS}/usr/bin/v4l2-compliance
    rm -f ${IMAGE_ROOTFS}/usr/bin/v4l2-ctl

    # Remove all iio_* binaries
    for bin in ${IMAGE_ROOTFS}/usr/bin/iio_*; do
        [ -f "$bin" ] && rm -f "$bin"
    done
}

trim_opendds() {
    # Remove optional OpenDDS libraries (saves ~8 MB)
    rm -f ${IMAGE_ROOTFS}/usr/lib/libOpenDDS_monitor.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libOpenDDS_Security.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libOpenDDS_Federator.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libOpenDDS_Model.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libOpenDDS_QOS_XML_XSC_Handler.so*
    
    # Remove unused ACE/TAO libraries (saves ~3 MB)
    rm -f ${IMAGE_ROOTFS}/usr/lib/libTAO_IDL_FE.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libTAO_CodecFactory.so*
    rm -f ${IMAGE_ROOTFS}/usr/lib/libTAO_Codeset.so*
}
