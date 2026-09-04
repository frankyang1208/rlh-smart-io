SUMMARY = "MySQL Timezone Management Script"
DESCRIPTION = "Scripts to configure MySQL timezone based on database settings"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
LICENSE = "CLOSED"

SRC_URI = " \
            file://mysql_timezone.sh \
            file://mysql-timezone.service \
          "

DEPENDS += " mariadb"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

# No compilation needed - pure bash scripts
TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
    # Nothing to compile - scripts are already in bash
    # Just ensure scripts have proper permissions
    chmod +x ${S}/mysql_timezone.sh
}

do_install() {
    # Install main script
    install -d ${D}${bindir}
    install -m 0755 ${S}/mysql_timezone.sh ${D}${bindir}/mysql_timezone.sh
    
    # Install systemd service
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/mysql-timezone.service ${D}${systemd_system_unitdir}/mysql-timezone.service
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "mysql-timezone.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/mysql_timezone.sh \
             ${systemd_system_unitdir}/mysql-timezone.service \
             "

# Runtime dependencies
RDEPENDS:${PN} = " \
    bash \
    mariadb \
    mariadb-client \
    util-linux \
    coreutils \
"

# Post-installation script
pkg_postinst:${PN}() {
    #!/bin/sh -e
    if [ -n "$D" ]; then
        # In target rootfs
        exit 0
    fi
    
    # On target device
    echo "mysql-timezone: Post-installation configuration..."
    
    # Reload systemd
    if command -v systemctl >/dev/null 2>&1; then
        systemctl daemon-reload || true
    fi
    
    # Run initial configuration
    if [ -f ${bindir}/mysql_timezone.sh ]; then
        ${bindir}/mysql_timezone.sh --init || {
            echo "Warning: Failed to initialize MySQL timezone"
        }
    fi
}

# Pre-removal script
pkg_prerm:${PN}() {
    #!/bin/sh -e
    if [ -n "$D" ]; then
        exit 0
    fi
    
    # Stop service before removal
    if command -v systemctl >/dev/null 2>&1; then
        systemctl stop mysql-timezone.service || true
    fi
}