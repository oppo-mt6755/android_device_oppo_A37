#include <android/multinetwork.h>
#include <errno.h>

// Match android.net.Network#getNetworkHandle() for the legacy MTK netId.
int setNetworkForSocket(unsigned net_id, int fd) {
    const net_handle_t handle = net_id == 0
            ? NETWORK_UNSPECIFIED : ((net_handle_t)net_id << 32) | 0xcafed00d;
    const int result = android_setsocknetwork(handle, fd);
    return result == -1 ? -errno : result;
}
