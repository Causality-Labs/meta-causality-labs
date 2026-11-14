SUMMARY = "Control script for the i.MX8MP Cortex-M7"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://m7ctl.sh \
           file://m7-modules.service \
"
S = "${WORKDIR}"

COMPATIBLE_MACHINE = "(mx8mp-nxp-bsp)"

inherit systemd

SYSTEMD_SERVICE:${PN} = "m7-modules.service"
SYSTEMD_AUTO_ENABLE = "enable"

RDEPENDS:${PN} = "kernel-module-rpmsg-char kernel-module-rpmsg-ctrl"

do_install() {
    install -d ${D}${sbindir}
    install -m 0755 ${S}/m7ctl.sh ${D}${sbindir}/m7ctl

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${S}/m7-modules.service ${D}${systemd_system_unitdir}/m7-modules.service
}
