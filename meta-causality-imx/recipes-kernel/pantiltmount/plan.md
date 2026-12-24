# smartsight pan/tilt mount – kernel driver roadmap

Driver: `pantilt-mount` (rpmsg + char device) on FRDM-i.MX8MP, talking to the M7 firmware
([smartsight-firmware](https://github.com/Causality-Labs/smartsight-firmware)).
Userspace: `libpantilt`.

- **Commands:** `ioctl` (and raw 12-byte `write` while porting tests)
- **Telemetry:** `read` + `poll` (20-byte `ss_tel` records, 50 Hz from the M7)

---

## Phase 1 – The bare minimum

- [x] **1. Loadable module.** Write `module_init`/`module_exit`, `MODULE_LICENSE("GPL")` and `pr_info`, plus an out-of-tree Makefile.
  - *Done when:* `insmod` and `rmmod` work and you see the messages in `dmesg`.
- [x] **2. Device number.** Get one with `alloc_chrdev_region()` and give it back on exit.
  - *Done when:* your major number appears in `/proc/devices`.
- [x] **3. cdev and file_operations.** Call `cdev_init`/`cdev_add` and add empty `open`/`release` handlers that just log. Make the node by hand with `mknod`.
  - *Done when:* `cat` on the node logs an open and a release.
- [x] **4. Automatic /dev node.** Use `class_create()` and `device_create()`.
  - *Done when:* the node appears and disappears on its own when you load and unload.
- [x] **5. Proper error unwinding.** Write the `goto err_x` ladder in init so that a failure at any step undoes every earlier step in reverse order.
  - *Done when:* a forced failure at each step leaves nothing behind.

## Phase 2 – Moving data

- [x] **6. read and write.** Use a fixed kernel buffer, `copy_to_user`/`copy_from_user` and `*ppos`.
  - *Done when:* `echo` then `cat` works, and `dd bs=1` behaves.
- [x] **7. Per-device state.** Put everything in a `struct pantilt_dev`, find it in `open` with `container_of`, and keep it in `filp->private_data`.
  - *Done when:* no file operation touches a global variable.
- [x] **8. A real FIFO.** Switch to `kfifo` so reads consume data, and call `stream_open()` in `open`.
  - *Done when:* two writes then one read gives both in order, and a second read returns nothing.

## Phase 3 – Concurrency and blocking

- [x] **9. Locking.** Protect the FIFO with a mutex, and make writes all-or-nothing.
  - *Done when:* the hammer test shows 0 corrupted lines.
- [x] **10. Blocking I/O.** Use `readq`/`writeq` wait queues: readers sleep while the FIFO is empty and writers sleep while it's full. Never sleep holding the mutex, and re-check the condition in a loop. Honour `O_NONBLOCK` with `-EAGAIN`, and return `-ERESTARTSYS` on a signal.
  - *Done when:* `cat` blocks until another shell writes, Ctrl-C gets it out, and the `O_NONBLOCK` test gives `EAGAIN`.
- [ ] **11. poll/select/epoll.** Implement `.poll` with `poll_wait` on both queues and return `EPOLLIN | EPOLLRDNORM` / `EPOLLOUT | EPOLLWRNORM` correctly.
  - *Done when:* `poll_test` times out with no data, wakes immediately on `echo`, and uses ~0% CPU while waiting.

## Phase 4 – A control interface

- [ ] **12. ioctl.** Make a uapi header with `_IO`/`_IOR` commands, for example clear the FIFO and get the fill level. Implement `unlocked_ioctl`, check every argument, return `-ENOTTY` for unknown commands, and add `compat_ptr_ioctl`.
  - *Done when:* a test program can clear the FIFO and read its fill level.
- [ ] **13. sysfs and debugfs.** Add `DEVICE_ATTR_RO` attributes such as `fill_level` and `overruns` through `dev_groups`, plus a debugfs file that dumps the internal state.
  - *Done when:* `cat .../fill_level` shows the right number.

## Phase 5 – Putting it on the rpmsg bus (FRDM-i.MX8MP + M7)

- [ ] **14. Give the M7 channel its own name.** In the firmware, change `rpmsg_ns_announce(..., "rpmsg-raw", ...)` to `"smartsight-pantilt"` so the generic `rpmsg_char` driver no longer grabs it. Add the missing `break` after the `SS_OP_PROBE` case. Start the M7 through remoteproc.
  - *Done when:* `/sys/bus/rpmsg/devices/` shows a `smartsight-pantilt` channel and `/dev/rpmsg0` no longer appears.
- [ ] **15. Register an rpmsg driver.** Add a `struct rpmsg_device_id` table with `"smartsight-pantilt"`, `MODULE_DEVICE_TABLE(rpmsg, ...)`, and a `struct rpmsg_driver` with probe, remove and callback. Register it in `__init` after `alloc_chrdev_region` and `class_create` (with its own unwind label), and unregister it in `__exit`. The callback calls `print_hex_dump` on whatever arrives.
  - *Done when:* starting the M7 runs probe, and stopping it runs remove.
- [ ] **16. Shared protocol header.** Turn `smartsight_message.h` into a uapi header using `__u8`, `__u16` and `__s32`. Keep the size checks (`static_assert(sizeof(struct ss_cmd) == 12)`, `== 20` for telemetry). The firmware, driver and library all use this one header.
  - *Done when:* all three compile against the same header and the size checks pass.
- [ ] **17. Probe sends PROBE.** The M7 only starts sending telemetry after Linux sends it something. In probe, send one 12-byte `SS_OP_PROBE` command with `rpmsg_send(rpdev->ept, ...)`.
  - *Done when:* after starting the M7, 20-byte telemetry hex dumps scroll through `dmesg` at 50 Hz.
- [ ] **18. Move the device into probe.** Number region and class stay in `__init`. Allocating `struct pantilt_dev`, `cdev_add` and `device_create` (parent `&rpdev->dev`, name `"pantilt-mount%d"`) move into probe, and teardown into remove. Store the struct with `dev_set_drvdata` and take minors from an `IDA`.
  - *Done when:* `/dev/pantilt-mount0` appears when the M7 starts and disappears when it stops.
- [ ] **19. write() sends commands.** Accept exactly 12 bytes (`-EINVAL` otherwise). Check the version, the opcode (`MOVE`, `CTRL` or `PROBE`) and the `CTRL` range, fill in the sequence number, then `rpmsg_send()` (or `rpmsg_trysend()` for `O_NONBLOCK`). Delete `writeq`.
  - *Done when:* writing `ENABLE` then `MOVE` from a test program moves the mount, and a malformed command gets `-EINVAL`.
- [ ] **20. The callback fills a telemetry FIFO.** Change the FIFO to whole records: `DECLARE_KFIFO(fifo, struct ss_tel, 64)`. The callback checks length and version, drops the **oldest** record when full (and counts an overrun), saves the latest record in the struct and wakes `readq`. It can't sleep, so the FIFO lock becomes a **spinlock**. `read()` returns whole 20-byte records only.
  - *Done when:* `read()` returns telemetry at 50 Hz, `poll` wakes on each record, and stopping reading for a few seconds raises `overruns` without stale data.
- [ ] **21. ioctl and sysfs for the mount.** `PANTILT_ENABLE`, `PANTILT_DISABLE`, `PANTILT_HOME` and `PANTILT_SET_POS` build and send a command (the firmware never replies). `PANTILT_GET_POS` returns the cached latest telemetry. Optionally, `PANTILT_WAIT_TELEMETRY` waits for the next record with a timeout. For sysfs: `pan`, `tilt` (read the cache; writing sends a `MOVE`), `enabled` and `overruns`.
  - *Done when:* `echo 9000 > .../pan` moves the mount, `cat .../pan` shows its position, and `GET_POS` matches.
- [ ] **22. The M7 going away.** `remove` can run while files are open or readers are blocked. Set a "gone" flag under the lock, wake `readq`, and return `-ENODEV` from all file operations afterwards. Free the struct only after the last `release`, using `cdev_device_add` and refcounting.
  - *Done when:* stopping the M7 while a reader is blocked returns an error cleanly, with no crash, and restarting it brings `/dev/pantilt-mount0` back.

## Phase 6 – The userspace library

- [ ] **23. libpantilt.** Write a small C library wrapping the driver: `pantilt_open/close`, `pantilt_enable/disable/home`, `pantilt_move(pan_deg, tilt_deg)`, `pantilt_get_position`, `pantilt_read_telemetry(timeout)` (`poll` + `read`), and `pantilt_fd()` for callers' own `poll`/`epoll` loops. Open with `O_NONBLOCK`, return errors as `-errno`, and use only the shared uapi header.
  - *Done when:* a 20-line example program can enable, sweep and home the mount.