# LineageOS 18.1 platform patches for OPPO A37

Each subdirectory mirrors a Git project path in the Android source tree.
[base-revisions.txt](base-revisions.txt) lists the LineageOS 18.1 revisions
used to generate and verify the series. From the source root, apply the
numbered patches to the corresponding clean projects.

```bash
a37_patches="$PWD/device/oppo/A37/patches"
while read -r project revision; do
    if [ "$(git -C "$project" rev-parse HEAD)" != "$revision" ]; then
        printf 'Check baseline for %s (verified at %s)\n' "$project" "$revision" >&2
    fi
    git -C "$project" apply --check "$a37_patches/$project/"*.patch || break
    git -C "$project" apply "$a37_patches/$project/"*.patch || break
done < "$a37_patches/base-revisions.txt"
```

## Kernel and device responsibilities

- The kernel supplies `getrandom` for both ARM ABIs and fixes truncation on
  sdcardfs. ADB uses the kernel's existing character-device gadget and the
  adapter in `system/core`. Switching it to FunctionFS would require a
  gadget backport plus USB mode and recovery regression testing.
- The device tree initializes the MediaTek Bluetooth NVRAM record and
  exports its address through Android's `ro.bt.bdaddr_path` interface.
  The Bluetooth stack patches still handle the controller's legacy feature
  pages and short H4 writes.
- The charger uses the existing health HAL and minui. Its LED backlight must
  follow userspace animation blanking and wake events.
- The legacy camera, audio and graphics blobs require compatible userspace
  ABI layouts and init/SELinux integration. Stagefright and the native window
  patches handle codec output format and buffer ownership fences in userspace.
- Settings and HIDL patches handle UI feature detection and avoid synchronous
  waits for optional vendor services. The Soong patches address host build
  tools and the bundled ARM64 linker.

The 17.1 branch retains the Android 10 patch series.
