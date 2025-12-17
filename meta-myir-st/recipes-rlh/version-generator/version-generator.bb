SUMMARY = "Generate a version file with current date"
LICENSE = "CLOSED"
SRC_URI = ""

# 获取当前日期（YYYYMMDD格式）
BUILD_DATETIME = "${@time.strftime('%Y%m%d%H%M', time.gmtime())}"

do_install() {
    install -d ${D}${localstatedir}
    
    # 生成固定格式：rlhsmart2output + 当前日期
    echo "rlhsmart2output${BUILD_DATETIME}" > ${D}${localstatedir}/version
}

do_configure[noexec] = "1"
do_compile[noexec] = "1"

FILES:${PN} = "${localstatedir}/version"