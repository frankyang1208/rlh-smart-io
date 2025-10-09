# linux-myir_%.bbappend

# 补丁文件存放路径
FILESEXTRAPATHS:prepend := "${THISDIR}/linux-myir/5.15/5.15.67/:"

# 添加所有补丁（包括 motorcomm）
SRC_URI += " \
    file://0023-v5.15-stm32mp-r2-Device-Tree-and-YT8521-driver-changed.patch \
"

# 确保补丁顺序正确（可选）
PATCHTOOL = "git"