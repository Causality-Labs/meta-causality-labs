FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Boot our DTB by default (overrides meta-imx-frdm's os08a20 fragment)
SRC_URI:append:imx8mpfrdm = " file://fdtfile.cfg"
