SUMMARY = "RLH Output Connection Application"
DESCRIPTION = "RLH Output Connection Application, it will connect to the Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
            file://output-system.c \
            file://output-system.h \
            file://GenericTypeDefs.h \
            file://output-system.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
  
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o output-system.o ${S}/output-system.c
   ${CXX} ${LDFLAGS} -o output-system output-system.o ${MYSQL_LIBS}

}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 output-system ${D}${bindir}/output-system
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/output-system.service  ${D}${systemd_system_unitdir}
}

#do_install () {
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "output-system.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

             
FILES:${PN} += " \
             ${bindir}/outnput-system \
             ${systemd_system_unitdir}/output-system.service \
             "             

RDEPENDS:${PN} = ""
