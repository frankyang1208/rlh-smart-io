SUMMARY = "RLH Output Connection Application"
DESCRIPTION = "RLH Output Connection Application, it will connect to the Input device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more Input"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
            file://io-system.c \
            file://io-system.h \
            file://GenericTypeDefs.h \
            file://io-system.service \
          "

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
  
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o io-system.o ${S}/io-system.c
   ${CXX} ${LDFLAGS} -o io-system io-system.o ${MYSQL_LIBS}

}


do_install (){
        install -d ${D}${bindir}
        install -m 0755 io-system ${D}${bindir}/io-system
        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/io-system.service  ${D}${systemd_system_unitdir}
}

#do_install () {
#
#}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "io-system.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

           
FILES:${PN} += " \
             ${bindir}/io-system \
             ${systemd_system_unitdir}/io-system.service \
             "             

RDEPENDS:${PN} = ""
