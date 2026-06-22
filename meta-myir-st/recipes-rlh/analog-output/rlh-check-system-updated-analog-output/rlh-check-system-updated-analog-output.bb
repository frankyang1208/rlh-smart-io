SUMMARY = "RLH Input Para Check"
DESCRIPTION = "RLH Input Para Check"

#LICENSE = "MIT"
#LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
LICENSE = "CLOSED"

SRC_URI = " \
            file://check-system-updated.cpp \
            file://check-system-updated.service \
          "

DEPENDS += " mariadb"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
  #Compile the application
 
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o check-system-updated.o ${S}/check-system-updated.cpp
   ${CXX} ${LDFLAGS} -o check-system-updated check-system-updated.o ${MYSQL_LIBS}
}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 check-system-updated ${D}${bindir}/check-system-updated
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/check-system-updated.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "check-system-updated.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

FILES:${PN} += " \
             ${bindir}/check-system-updated \
             ${systemd_system_unitdir}/check-system-updated.service \
             "              

# do_install () {
# 
# } 
# 
# FILES:{PN} = ""

RDEPENDS:${PN} = ""
