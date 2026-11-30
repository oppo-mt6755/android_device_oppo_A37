# LineageOS 23.2 platform patches

These patches capture the platform source changes in the Android 16 A37m
bring-up checkout. The [series](series.tsv) records the exact source revision
used for each project. The changes cover image staging, kernel headers, low
memory build settings, legacy audio and video, Power HAL fallback, telephony and
IMS, Bluetooth, GNSS, NFC, sensors, BPF, cgroups, GPU accounting and SELinux
property labels. The Messaging fix handles builds that omit AppWidgetService.

From the Android source root, with the matching A37 device, kernel and vendor
branches checked out:

```sh
device/oppo/A37/tools/apply-platform-patches.sh --check
device/oppo/A37/tools/apply-platform-patches.sh --apply
```

The helper checks every project before changing any worktree, leaves the
patches unstaged, and skips patches that are already applied. It expects the
source revisions in `series.tsv`. For a newer revision, review and rebase the
corresponding patch in its source repository before building. The 17.1 patches
outside this directory do not apply to 23.2.

Use `lunch lineage_A37-bp4a-userdebug` after sourcing `build/envsetup.sh`. On
a build host with about 32 GiB of RAM, `GOMEMLIMIT=20GiB` and `GOMAXPROCS=12`
were used alongside `-j18` for the test ROM.

A complete build from these branches has not been rerun. The 2026-11-28 test
ZIP used the tested GCC-built kernel and TWRP, because the generated Lineage
recovery exceeded the 16 MiB recovery partition. It was packaged from
target-files with `ota_from_target_files`; the full `bacon` target also
reported a legacy VINTF compatibility failure. The patch series does not
disable that check or embed either boot or recovery images.
