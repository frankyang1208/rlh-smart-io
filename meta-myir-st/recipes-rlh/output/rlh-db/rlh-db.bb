SUMMARY = "Copy pre defined database to the image"

DESCRIPTION = "RLH mysql database"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

PV = "0.1"
PR = "v1"

SRC_URI = " \
           file://licenses/GPL-2 \
           file://smart_db \
           file://mysql \
           file://performance_schema \
          "
          
S = "${WORKDIR}"

inherit extrausers

EXTRA_USERS_PARAMS = " groupadd mysql; \
                       useradd -g mysql -p '' mysql; \
                       usermod -a -G mysql root \
                     "

do_install (){
        install -d ${D}/var/lib/mysql/smart_db
        install -d ${D}/var/lib/mysql/mysql
        install -d ${D}/var/lib/mysql/performance_schema
        
        cp --preserve=mode,timestamps -R ${S}/smart_db/* ${D}/var/lib/mysql/smart_db
        cp --preserve=mode,timestamps -R ${S}/mysql/* ${D}/var/lib/mysql/mysql
        cp --preserve=mode,timestamps -R ${S}/performance_schema/* ${D}/var/lib/mysql/performance_schema
}



FILES:${PN} += "/var/lib/mysql/smart_db/* \
                /var/lib/mysql/mysql/* \
                /var/lib/mysql/performance_schema/* \
               " 

RDEPENDS:${PN} = " "

pkg_postinst_ontarget:${PN}() {
    chown -R mysql:mysql /var/lib/mysql/
}
