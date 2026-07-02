SUMMARY = "OPC UA server for Smart Input and data Scanning"
DESCRIPTION = "OPC UA server application for server opcua client and sanning input status based on database configuration"
HOMEPAGE = ""
LICENSE = "CLOSED"

# Source files
SRC_URI = " \
    file://opcua_server.cpp \
    file://CMakeLists.txt \
    file://rlh-opcua-server.service \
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

# # Install executable and service
# do_install() {
#     install -d ${D}${bindir}
#     
#     # Install OPC UA server if built
#     if [ -f ${B}/opcua_server ]; then
#         install -m 0755 ${B}/opcua_server ${D}${bindir}/
#     fi
#     
#     # Install systemd service
#     install -d ${D}${systemd_system_unitdir}
#     install -m 0644 ${S}/rlh-opcua-server.service ${D}${systemd_system_unitdir}
# }
# 
# # Systemd configuration
# SYSTEMD_PACKAGES = "${PN}"
# SYSTEMD_SERVICE:${PN} = "rlh-opcua-server.service"
# SYSTEMD_AUTO_ENABLE:${PN} = "disable"
# 
# # Package files
# FILES:${PN} = " \
#     ${bindir}/opcua_server \
#     ${systemd_system_unitdir}/rlh-opcua-server.service \
# "
# 
# # Ensure binary is stripped
# INHIBIT_PACKAGE_STRIP = "0"

do_install() {
 
}