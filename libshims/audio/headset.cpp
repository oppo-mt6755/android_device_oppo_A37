#include <fcntl.h>
#include <unistd.h>

// The MTK factory loopback queries only these two legacy audio device bits.
extern "C" int getWiredAudioDeviceState(unsigned device, const char*)
        __asm__("_ZN7android11AudioSystem24getDeviceConnectionStateEjPKc");

extern "C" int getWiredAudioDeviceState(unsigned device, const char*) {
    constexpr unsigned kWiredHeadset = 0x4;
    constexpr unsigned kWiredHeadphone = 0x8;
    if (device != kWiredHeadset && device != kWiredHeadphone) return 0;

    const int fd = open("/sys/class/switch/h2w/state", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    char state;
    const ssize_t bytes = read(fd, &state, sizeof(state));
    close(fd);
    return bytes == sizeof(state) && state == (device == kWiredHeadset ? '1' : '2');
}
