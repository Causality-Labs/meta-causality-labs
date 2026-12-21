SUMMARY = "Pan-tilt mount kernel driver"
DESCRIPTION = "Out-of-tree Linux kernel module for the Causality Labs pan-tilt mount."
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/GPL-2.0-only;md5=801f80980d171dd6425610833a22dbe6"

inherit module

SRC_URI = " \
    file://Makefile \
    file://pantilt-mount.c \
"

S = "${WORKDIR}"

# module.bbclass packages pantilt-mount.ko as kernel-module-pantilt-mount;
# let images pull it in by either name.
RPROVIDES:${PN} += "kernel-module-pantilt-mount"

# Uncomment to load the module at boot (writes /etc/modules-load.d/).
# KERNEL_MODULE_AUTOLOAD += "pantilt-mount"
