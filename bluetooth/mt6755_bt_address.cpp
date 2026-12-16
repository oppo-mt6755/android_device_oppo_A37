/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <android-base/file.h>
#include <android-base/stringprintf.h>
#include <dlfcn.h>
#include <log/log.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr int kBluetoothLid = 1;
constexpr int kRecordSize = 64;
constexpr int kAddressSize = 6;
constexpr int kChecksumSize = 2;
constexpr char kAddressPath[] = "/nvdata/bt_address";

// The stock MT6755 record used by libcustom_nvram and libbluetooth_mtk.
constexpr uint8_t kDefaultRecord[kRecordSize] = {
    0x00, 0x00, 0x46, 0x03, 0x26, 0x01, 0x60, 0x00,
    0x23, 0x10, 0x00, 0x00, 0x07, 0x80, 0x00, 0x06,
    0x05, 0x07, 0x03, 0x40, 0x1f, 0x40, 0x1f, 0x00,
    0x04, 0x80, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00,
};

// F_ID in the 64-bit MediaTek NVRAM ABI.
struct NvramFile {
    int fd;
    int lid;
    bool read_only;
};

bool update_address(int fd, int record_size, int record_count, uint8_t* address) {
    struct stat info {};
    uint8_t record[kRecordSize];
    if (record_size != kRecordSize || record_count != 1 ||
        fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        (info.st_size != kRecordSize && info.st_size != kRecordSize + kChecksumSize) ||
        !android::base::ReadFullyAtOffset(fd, record, sizeof(record), 0)) {
        ALOGE("Unexpected Bluetooth NVRAM record");
        return false;
    }

    const uint8_t zero[kRecordSize] = {};
    if ((record[0] & 1) == 0 && memcmp(record, zero, kAddressSize) != 0 &&
        memcmp(record, kDefaultRecord, kAddressSize) != 0) {
        memcpy(address, record, kAddressSize);
        return true;
    }

    // Restore the radio settings for a blank record before filling in its address.
    uint8_t erased[kRecordSize];
    memset(erased, 0xff, sizeof(erased));
    const bool blank = memcmp(record, zero, sizeof(record)) == 0 ||
                       memcmp(record, erased, sizeof(record)) == 0;
    if (blank) memcpy(record, kDefaultRecord, sizeof(record));
    arc4random_buf(record, kAddressSize);
    record[0] = (record[0] & 0xfc) | 0x02;
    if (lseek(fd, 0, SEEK_SET) < 0 ||
        !android::base::WriteFully(fd, record, blank ? kRecordSize : kAddressSize)) {
        ALOGE("Could not write Bluetooth address: %m");
        return false;
    }
    memcpy(address, record, kAddressSize);
    ALOGI("Generated a persistent Bluetooth address");
    return true;
}

}  // namespace

int main() {
    void* library = dlopen("libnvram.so", RTLD_NOW);
    if (!library) {
        ALOGE("Could not load libnvram: %s", dlerror());
        return 1;
    }
    const auto open_record = reinterpret_cast<NvramFile (*)(int, int*, int*, bool)>(
            dlsym(library, "NVM_GetFileDesc"));
    const auto close_record = reinterpret_cast<bool (*)(NvramFile)>(
            dlsym(library, "NVM_CloseFileDesc"));
    if (!open_record || !close_record) {
        ALOGE("Could not resolve the Bluetooth NVRAM API");
        return 1;
    }

    // The stock library restores missing records and refreshes their checksum on close.
    int record_size = 0;
    int record_count = 0;
    const NvramFile file = open_record(kBluetoothLid, &record_size, &record_count, false);
    if (file.fd < 0) {
        ALOGE("Could not open the Bluetooth NVRAM record");
        return 1;
    }
    uint8_t address[kAddressSize];
    const bool updated = update_address(file.fd, record_size, record_count, address);
    if (!close_record(file)) {
        ALOGE("Could not finish updating the Bluetooth NVRAM record");
        return 1;
    }
    if (!updated) return 1;

    // The Android Bluetooth HAL reads the address as text. The controller uses
    // the same address from the binary NVRAM record.
    const auto text = android::base::StringPrintf("%02x:%02x:%02x:%02x:%02x:%02x",
            address[0], address[1], address[2], address[3], address[4], address[5]);
    if (!android::base::WriteStringToFile(text, kAddressPath, 0644, 0, 1000)) {
        ALOGE("Could not export the Bluetooth address: %m");
        return 1;
    }
    return 0;
}
