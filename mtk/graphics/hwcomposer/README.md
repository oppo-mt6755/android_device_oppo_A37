# MediaTek framebuffer composer

The MTK gralloc module dispatches only `gpu0` and `extra`. It still exports
`framebuffer_device_open`, used here to obtain the actual framebuffer metrics.
Its `fb_post` logs that ION_FB_HEAP presentation is unimplemented and shows only
the first frame. The composer imports the GPU-composed client target through
the MediaTek display session and scans it out directly. SurfaceFlinger uses
three client target buffers to leave room for an in-progress frame.
Opening HWC preserves the inherited framebuffer mode and the LK splash colors.
The framebuffer fallback switches to RGBA after copying the first complete
frame into the page selected by that same mode change.
`FBIOPUT_VSCREENINFO` clears the vendor kernel's
`FB_ACTIVATE_NO_UPDATE` state before the first pan. It must set
`FB_ACTIVATE_FORCE`: the kernel reports activate=NOW even while its private
no_update flag is set, so an otherwise identical mode would skip fb_check_var
and silently ignore all pans. Hardware trigger counts and user-visible panel
output confirmed this on the tested target.

The code queries buffer dimensions, stride and format through the public
`gralloc_extra_query` C ABI, rather than assuming a private native-handle layout.
Query constants 10/11/12/15 are defined in MediaTek's published header:
https://github.com/archermind/MTK_X20_BASE_AOSP/blob/master/vendor/amt/libs/mt6797_64/libgralloc_extra/include/ui/gralloc_extra.h
They are validated against the live target buffer metadata before copying.

The composer waits for the GPU acquire fence before reading the target. The
display driver's input fence keeps the target alive until it is replaced.
HWC2On1Adapter reports the previous frame's fence as the current present fence.
If direct scanout stalls, the composer blanks the panel and checks that the
outstanding fence has signaled before switching to the framebuffer copy path.
Vsync uses the MTK display IRQ timestamp ioctl, with paced software fallback;
the kernel wait is bounded to handle panel shutdown. SurfaceFlinger sync
framework support is enabled.

During Android 10 bring-up, the copy took 37–40 ms per frame with libc
`memcpy` and 19–21 ms with NEON.

MTK overlay composition uses up to four display inputs. When some layers need
the GPU, the client target occupies one input and represents a contiguous range
of layers. Compatible hardware inputs may appear above or below it in Z order.
The composer returns a release fence for each input. If submission fails, it
requests a new frame with all layers composed by the GPU.
Set `debug.vendor.hwc.mtk_overlay=false` to disable layer promotion.
