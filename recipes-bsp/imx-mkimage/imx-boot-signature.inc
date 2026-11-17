LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COREBASE}/meta/files/common-licenses/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit cst hab deploy mx8-fuse-commands-helper

DEPENDS += "\
    bc-native \
    var-cst-signer-native \
    var-hab-certs \
"

# This package aggregates output deployed by other packages,
# so set the appropriate dependencies
do_compile[depends] += "var-hab-certs:do_deploy"

BOOT_IMAGE_SD = "imx-boot-${MACHINE}-sd.bin-${SIGNED_TARGET}"
BOOT_TOOLS = "imx-boot-tools"
BOOT_NAME = "imx-boot"

UBOOT_IMAGE = "signed-${BOOT_IMAGE_SD}"

# Signs the imx-boot image. This command assumes that the PKI tree was generated.
do_sign_boot_image() {
    bbnote "Signing boot image"

    SIGNDIR="${S}"
}

do_sign_boot_image:append:hab4() {
    # Use user defined keys
    install -m 0755 ${DEPLOY_DIR_IMAGE}/${BOOT_TOOLS}/csf_hab4.cfg.sample ${SIGNDIR}/csf.cfg
}

do_sign_boot_image:append() {
    # Check if SD image is available
    if [ ! -e "${SIGNDIR}/${BOOT_IMAGE_SD}" ]; then
        bbfatal 'imx-boot SD image is not available to sign'
    fi
    # Generate signed image using cst_signer
    ${DEPLOY_DIR_IMAGE}/${BOOT_TOOLS}/imx_signer -d -i ${SIGNDIR}/${BOOT_IMAGE_SD} -c ${SIGNDIR}/csf.cfg
    if [ ! -e "${SIGNDIR}/signed-${BOOT_IMAGE_SD}" ]; then
        bbfatal 'Image signing failed'
    fi
}

do_compile:append() {
    do_sign_boot_image
}

do_deploy:append() {
    # Copy signed image to DEPLOYDIR and link it to boot image
    if [ -e "${S}/${UBOOT_IMAGE}" ]; then
        install -m 0644 "${S}/${UBOOT_IMAGE}" "${DEPLOYDIR}/"
        ln -sf "${UBOOT_IMAGE}" "${DEPLOYDIR}/${UUU_BOOTLOADER}"
        cp "${DEPLOYDIR}/${UUU_BOOTLOADER}" "${DEPLOYDIR}/${UUU_BOOTLOADER}.tagged"
        stat -L -cUUUBURNXXOEUZX7+A-XY5601QQWWZ%sEND \
             "${DEPLOYDIR}/${UUU_BOOTLOADER}.tagged" \
             >> "${DEPLOYDIR}/${UUU_BOOTLOADER}.tagged"
    else
        bbfatal "ERROR: Could not deploy Signed image"
    fi
}

addtask do_deploy after do_compile

PACKAGE_ARCH = "${MACHINE_ARCH}"

COMPATIBLE_MACHINE = "mx8-generic-bsp"
