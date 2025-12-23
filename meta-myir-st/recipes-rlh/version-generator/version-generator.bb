SUMMARY = "Generate a version file with current datetime"
LICENSE = "CLOSED"
SRC_URI = ""

# 定义变量和默认值
PREFIX ?= "rlhsmart2"
X_TYPE ?= "output"

do_install[nostamp] = "1"

do_install() {
    install -d ${D}${localstatedir}
    
    # 使用 date 命令获取 YYYYMMDDHHMM 格式的时间戳 
    CURRENT_DATETIME=$(date +%Y%m%d%H%M)
    echo "${PREFIX}${X_TYPE}${CURRENT_DATETIME}" > ${D}${localstatedir}/version
}

do_configure[noexec] = "1"
do_compile[noexec] = "1"

FILES:${PN} = "${localstatedir}/version"