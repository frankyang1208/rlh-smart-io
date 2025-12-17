# A/B image type class for STM32MP
#
# This class adds support for building two rootfs images (A and B slots)
# for A/B update systems.

# Inherit the base image class
inherit image_types

# Define A/B image types
IMAGE_TYPES_AB = "ext4-ab"

# Function to create A/B images
IMAGE_CMD:ext4-ab() {
    # Create rootfs A
    create_rootfs_image "a"
    
    # Create rootfs B
    create_rootfs_image "b"
}

# Helper function to create a single rootfs image
create_rootfs_image() {
    local slot=$1
    local image_name="${IMAGE_NAME}-${slot}"
    local rootfs_label="rootfs-${slot}"
    
    echo "Creating rootfs image for slot ${slot}: ${image_name}"
    
    # Create the rootfs directory
    rm -rf ${WORKDIR}/rootfs-${slot}
    mkdir -p ${WORKDIR}/rootfs-${slot}
    
    # Populate the rootfs (using the same content for both slots initially)
    # In a real implementation, you might want different content per slot
    cp -a ${IMAGE_ROOTFS}/* ${WORKDIR}/rootfs-${slot}/ 2>/dev/null || true
    
    # Add slot identification
    echo "slot=${slot}" > ${WORKDIR}/rootfs-${slot}/etc/ab_slot
    echo "build_date=$(date)" >> ${WORKDIR}/rootfs-${slot}/etc/ab_slot
    echo "version=${IMAGE_VERSION}" >> ${WORKDIR}/rootfs-${slot}/etc/ab_slot
    
    # Create the ext4 image
    make_ext4fs -l ${STM32MP_ROOTFS_SIZE}K \
                -L ${rootfs_label} \
                ${DEPLOY_DIR_IMAGE}/${image_name}.ext4 \
                ${WORKDIR}/rootfs-${slot}
    
    # Create a symlink for easier access
    cd ${DEPLOY_DIR_IMAGE}
    ln -sf ${image_name}.ext4 rootfs-${slot}.ext4
}

# Add deployment task for A/B images
do_deploy:append() {
    # Create A/B flash layout file
    cat > ${DEPLOY_DIR_IMAGE}/FlashLayout_${MACHINE}_ab.tsv << EOF
#Opt	Id	Name	Type	IP	Offset	Binary
-	0x01	fsbl1	Binary	none	0x00000000	tf-a-${MACHINE}.stm32
-	0x04	fsbl2	Binary	none	0x00000000	tf-a-${MACHINE}.stm32
-	0x05	metadata1	Binary	none	0x00000000	metadata.bin
-	0x06	metadata2	Binary	none	0x00000000	metadata.bin
-	0x03	fip-a	FIP	none	0x00000000	fip-${MACHINE}.bin
-	0x07	fip-b	FIP	none	0x00000000	fip-${MACHINE}.bin
P	0x08	u-boot-env	System	none	0x00000000	
P	0x09	bootfs	System	none	0x00000000	boot.vfat
P	0x0A	vendorfs	FileSystem	none	0x00000000	vendorfs.ext4
P	0x0B	rootfs-a	FileSystem	none	0x00000000	rootfs-a.ext4
P	0x0C	rootfs-b	FileSystem	none	0x00000000	rootfs-b.ext4
P	0x0D	userfs	FileSystem	none	0x00000000	userfs.ext4
EOF
    
    echo "A/B images created:"
    echo "  - rootfs-a.ext4"
    echo "  - rootfs-b.ext4"
    echo "  - FlashLayout_${MACHINE}_ab.tsv"
}