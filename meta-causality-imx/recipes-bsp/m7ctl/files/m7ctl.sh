#!/bin/sh
# Control the Cortex-M7 through remoteproc.

RPROC=/sys/class/remoteproc/remoteproc0
DEFAULT_FW=smartsight_firmware_cm7.elf

usage() {
    echo "Usage: m7ctl {modules|load [firmware]|start|stop|status}"
    echo ""
    echo "Examples:"
    echo "  m7ctl load"
    echo "  m7ctl load $DEFAULT_FW"
    echo "  m7ctl start"
    echo "  m7ctl status"
    echo "  m7ctl stop"
    echo ""
    echo "[firmware] is a file name in /lib/firmware (default: $DEFAULT_FW)."
    exit 1
}

case "$1" in
    modules)
        modprobe rpmsg_char
        modprobe rpmsg_ctrl
        ;;
    load)
        echo "${2:-$DEFAULT_FW}" > $RPROC/firmware
        ;;
    start)
        echo start > $RPROC/state
        ;;
    stop)
        echo stop > $RPROC/state
        ;;
    status)
        cat $RPROC/state
        ;;
    *)
        usage
        ;;
esac
