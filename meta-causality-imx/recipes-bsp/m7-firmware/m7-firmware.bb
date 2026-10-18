SUMMARY = "Cortex-M7 firmware for the i.MX8MP, loaded by remoteproc"
DESCRIPTION = "Installs prebuilt M7 ELF images (built with the MCUXpresso SDK) into /lib/firmware."

LICENSE = "CLOSED"

# Drop the M7 .elf files built with the MCUXpresso SDK into files/ and list them
# here, e.g. M7_FIRMWARE = "rpmsg_lite_str_echo_rtos.elf". Left empty so the
# layer parses before any firmware has been added.
M7_FIRMWARE ?= ""

ALLOW_EMPTY:${PN} = "1"

SRC_URI = "${@' '.join('file://' + f for f in d.getVar('M7_FIRMWARE').split())}"

S = "${WORKDIR}"

COMPATIBLE_MACHINE = "(mx8mp-nxp-bsp)"

do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install() {
    install -d ${D}${nonarch_base_libdir}/firmware
    for fw in ${M7_FIRMWARE}; do
        install -m 0644 ${S}/${fw} ${D}${nonarch_base_libdir}/firmware/
    done
}

FILES:${PN} = "${nonarch_base_libdir}/firmware"

# Firmware images are bare-metal M7 binaries, not Linux userspace
INSANE_SKIP:${PN} += "arch ldflags textrel"
INHIBIT_PACKAGE_STRIP = "1"
INHIBIT_PACKAGE_DEBUG_SPLIT = "1"
INHIBIT_SYSROOT_STRIP = "1"
