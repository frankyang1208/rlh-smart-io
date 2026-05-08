SUMMARY = "MQTT Publisher and Subscriber for relay control"
DESCRIPTION = "MQTT client applications for publishing GPIO states and subscribing to relay commands"
HOMEPAGE = ""
LICENSE = "CLOSED"

# Source files
SRC_URI = " \
    file://mqtt_publisher.cpp \
    file://mqtt_subscriber.cpp \
    file://CMakeLists.txt \
    file://rlh-mqtt-publisher.service \
    file://rlh-mqtt-subscriber.service \
"

S = "${WORKDIR}"

# Dependencies
DEPENDS = " \
    mariadb \
    openssl \
    paho-mqtt-c \
    paho-mqtt-cpp \
    jsoncpp \
    nlohmann-json \
"

RDEPENDS_${PN} = " \
    mariadb \
    jsoncpp \
    paho-mqtt-c \
    paho-mqtt-cpp \
"

# Inherit cmake
inherit cmake systemd

# Specify CMake build directory
B = "${WORKDIR}/build"

# Optional: Enable debug mode
# EXTRA_OECMAKE = "-DENABLE_DEBUG=ON"

# Install both executables
do_install() {
    install -d ${D}${bindir}
    
    # Install publisher if built
    if [ -f ${B}/mqtt_publisher ]; then
        install -m 0755 ${B}/mqtt_publisher ${D}${bindir}/
    fi
    
    # Install subscriber if built
    if [ -f ${B}/mqtt_subscriber ]; then
        install -m 0755 ${B}/mqtt_subscriber ${D}${bindir}/
    fi
    
    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-mqtt-publisher.service  ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/rlh-mqtt-subscriber.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "rlh-mqtt-publisher.service rlh-mqtt-subscriber.service"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

# Package both executables
FILES_${PN} = " \
    ${bindir}/mqtt_publisher \
    ${bindir}/mqtt_subscriber \
    ${systemd_system_unitdir}/rlh-mqtt-publisher.service \
    ${systemd_system_unitdir}/rlh-mqtt-subscriber.service \
"

# Ensure both binaries are stripped
INHIBIT_PACKAGE_STRIP = "0"

# do_install() {
#  
# }