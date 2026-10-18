FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://usb-serial.cfg \
            file://imx8mp-causality.dts"
DELTA_KERNEL_DEFCONFIG += "usb-serial.cfg"

# Out-of-tree board DTS: drop it next to the NXP ones so its includes resolve
do_configure:append() {
    cp ${WORKDIR}/imx8mp-causality.dts ${S}/arch/arm64/boot/dts/freescale/
}