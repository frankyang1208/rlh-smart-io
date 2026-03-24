SUMMARY = "RLH Output Connection Application"
DESCRIPTION = "RLH Output Connection Application, it will connect to the Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
            file://smart_io_init.c \
            file://smart_io_init.service \
          "
          
S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
   #Compile the application

   ${CXX} ${CXXFLAGS} -c -o smart_io_init.o ${S}/smart_io_init.c 
   ${CXX} ${LDFLAGS} -o smart_io_init smart_io_init.o
}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 smart_io_init ${D}${bindir}/smart_io_init
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/smart_io_init.service  ${D}${systemd_system_unitdir}
}

#do_install () {
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "smart_io_init.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

             
FILES:${PN} += " \
             ${bindir}/smart_io_init \
             ${systemd_system_unitdir}/smart_io_init.service \
             "             

RDEPENDS:${PN} = ""
