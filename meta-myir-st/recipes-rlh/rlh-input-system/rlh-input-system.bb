SUMMARY = "RLH Input Connection Application"
DESCRIPTION = "RLH Input Connection Application, it will connect to the Output device with TCP/TCP-SSL, also it will work as a server which can connect 1 or more output"

LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

#SRC_URI = " \
#            file://ca.crt \
#            file://client.crt \
#            file://client.key \
#            file://input-system.c \
#            file://input-system.h \
#            file://GenericTypeDefs.h \
#            file://input-system.service \
#          "
          
SRC_URI = " \
            file://input-system.c \
            file://input-system.h \
            file://GenericTypeDefs.h \
            file://input-system.service \
          "          

DEPENDS += " mariadb openssl"

S = "${WORKDIR}"

inherit autotools pkgconfig systemd

TARGET_CC_ARCH += "${LDFLAGS}"

do_compile() {
    #${CC} ${CFLAGS} -I${STAGING_INCDIR}/modbus -o modbus-test-server ${S}/random-test-server.c -lmodbus
    #${CXX} ${CXXFLAGS} -I{STAGING_INCDIR}/mysql -I{STAGING_INCDIR}/openssl -o input-system ${S}/input-system.c
    
   MYSQL_CFLAGS=`mysql_config --cflags`
   MYSQL_LIBS=`mysql_config --libs`
   
   #Compile the application
   ${CXX} ${CXXFLAGS} ${MYSQL_CFLAGS} -c -o input-system.o ${S}/input-system.c
   ${CXX} ${LDFLAGS} -o input-system input-system.o ${MYSQL_LIBS}

}


#do_install (){
#        install -d ${D}/usr/local/certs
#        install -m 0755 ${S}/client.crt ${D}/usr/local/certs/client.crt
#        
#        install -d ${D}/usr/local/private
#        install -m 0755 ${S}/ca.crt ${D}/usr/local/private/ca.crt
#        install -m 0755 ${S}/client.key ${D}/usr/local/private/client.key
#        
#        install -d ${D}${bindir}
#        install -m 0755 input-system ${D}${bindir}/input-system
#
#        
#        install -d ${D}${systemd_system_unitdir}
#        install -m 0644 ${S}/input-system.service  ${D}${systemd_system_unitdir}
#}

do_install (){
        install -d ${D}${bindir}
        install -m 0755 input-system ${D}${bindir}/input-system

        
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${S}/input-system.service  ${D}${systemd_system_unitdir}
}

SYSTEMD_PACKAGES = "${PN}"
INITSCRIPT_PACKAGES = "${PN}"
SYSTEMD_SERVICE:${PN} = "input-system.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"


#FILES:${PN} += " \
#             /usr/local/private/client.key \
#             /usr/local/private/ca.crt \
#             /usr/local/certs/client.crt \
#             ${bindir}/input-system \
#             ${systemd_system_unitdir}/input-system.service \
#             " 
             
FILES:${PN} += " \
             ${bindir}/input-system \
             ${systemd_system_unitdir}/input-system.service \
             "             

RDEPENDS:${PN} = ""
