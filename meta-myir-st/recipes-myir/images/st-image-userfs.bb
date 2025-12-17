SUMMARY = "STM32MP userfs Image"
LICENSE = "MIT"

include recipes-st/images/st-image-partitions.inc

# Define to null ROOTFS_MAXSIZE
IMAGE_ROOTFS_MAXSIZE = ""

# Add specific package for our image:
PACKAGE_INSTALL += " \
    ${@bb.utils.contains('MACHINE_FEATURES', 'm4copro', 'm4projects-stm32mp1-userfs', '', d)} \
    linux-examples-stm32mp1-userfs \
    "

# Add demo application described on specific packagegroup
PACKAGE_INSTALL += " \
    packagegroup-st-demo \
    "
    
# ======================================================
# 取消不需要的包安装
# ======================================================
# 方法A: 清空PACKAGE_INSTALL添加的内容
PACKAGE_INSTALL:remove = " \
    ${@bb.utils.contains('MACHINE_FEATURES', 'm4copro', 'm4projects-stm32mp1-userfs', '', d)} \
    linux-examples-stm32mp1-userfs \
    packagegroup-st-demo \
    "

# 方法B: 直接重置为仅需要的包
# PACKAGE_INSTALL = ""

# 方法C: 保留其他可能需要的包，只删除特定的
PACKAGE_INSTALL:remove = " linux-examples-stm32mp1-userfs "
PACKAGE_INSTALL:remove = " packagegroup-st-demo "    

# SUMMARY = "STM32MP userfs Image"
# LICENSE = "MIT"
# 
# include recipes-st/images/st-image-partitions.inc
# 
# # Define to null ROOTFS_MAXSIZE
# IMAGE_ROOTFS_MAXSIZE = ""
# 
# # Add specific package for our image:
# PACKAGE_INSTALL += " \
#     ${@bb.utils.contains('MACHINE_FEATURES', 'm4copro', 'm4projects-stm32mp1-userfs', '', d)} \
#     linux-examples-stm32mp1-userfs \
#     "
# 
# # Add demo application described on specific packagegroup
# PACKAGE_INSTALL += " \
#     packagegroup-st-demo \
#     "
