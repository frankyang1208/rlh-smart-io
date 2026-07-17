SUMMARY = "OPC UA Client for relay control and data monitoring"
DESCRIPTION = "OPC UA client application for reading data from OPC UA server and controlling relays based on database configuration"
HOMEPAGE = ""
LICENSE = "CLOSED"

# Source files
SRC_URI = " \
    file://opcua_client.cpp \
    file://CMakeLists.txt \
    file://rlh-opcua-client.service \
"

S = "${WORKDIR}"

# Dependencies
DEPENDS = " \
    mariadb \
    openssl \
    open62541 \
"

RDEPENDS:${PN} = " \
    mariadb \
    open62541 \
"

# Add nlohmann-json to DEPENDS
# DEPENDS += " nlohmann-json"


# Inherit cmake and systemd
inherit cmake systemd

# Specify CMake build directory
B = "${WORKDIR}/build"

# CMake options (disable Pub/Sub if needed)
EXTRA_OECMAKE = " \
    -DUA_ENABLE_PUBSUB=OFF \
    -DUA_ENABLE_PUBSUB_INFORMATIONMODEL=OFF \
"

# Optional: Enable debug mode (uncomment if needed)
# EXTRA_OECMAKE:append = " -DENABLE_DEBUG=ON"

# Install executable and service
# do_install() {
#     install -d ${D}${bindir}
#     
#     # Install OPC UA client if built
#     if [ -f ${B}/opcua_client ]; then
#         install -m 0755 ${B}/opcua_client ${D}${bindir}/
#     fi
#     
#     # Install systemd service
#     install -d ${D}${systemd_system_unitdir}
#     install -m 0644 ${S}/rlh-opcua-client.service ${D}${systemd_system_unitdir}
# }
# 
# # Systemd configuration
# SYSTEMD_PACKAGES = "${PN}"
# SYSTEMD_SERVICE:${PN} = "rlh-opcua-client.service"
# SYSTEMD_AUTO_ENABLE:${PN} = "disable"
# 
# # Package files
# FILES:${PN} = " \
#     ${bindir}/opcua_client \
#     ${systemd_system_unitdir}/rlh-opcua-client.service \
# "
# 
# # Ensure binary is stripped
# INHIBIT_PACKAGE_STRIP = "1"

do_install() {
 
}