#include <binder/IPCThreadState.h>
#include <binder/IServiceManager.h>
#include <binder/Parcel.h>
#include <unistd.h>

android::sp<android::IBinder> legacy_interface_as_binder(const android::IInterface*)
        __asm__("_ZN7android10IInterface8asBinderEv");

android::sp<android::IBinder> legacy_interface_as_binder(const android::IInterface* self) {
    return android::IInterface::asBinder(self);
}

// The platform Binder implements PermissionCache, but vendor Binder omits it.
bool legacy_check_calling_permission(const android::String16& permission)
        __asm__("_ZN7android15PermissionCache22checkCallingPermissionERKNS_8String16E");

bool legacy_check_calling_permission(const android::String16& permission) {
    using namespace android;

    const auto* state = IPCThreadState::self();
    const pid_t pid = state->getCallingPid();
    const uid_t uid = state->getCallingUid();
    if (uid == 0 || pid == getpid()) {
        return true;
    }

    const auto controller = defaultServiceManager()->checkService(String16(u"permission"));
    if (controller == nullptr) {
        return false;
    }

    // IPermissionController.checkPermission is the first legacy transaction.
    constexpr uint32_t checkPermission = IBinder::FIRST_CALL_TRANSACTION;
    Parcel request;
    Parcel reply;
    if (request.writeInterfaceToken(String16(u"android.os.IPermissionController")) != OK ||
        request.writeString16(permission) != OK || request.writeInt32(pid) != OK ||
        request.writeInt32(uid) != OK ||
        controller->transact(checkPermission, request, &reply) != OK ||
        reply.readExceptionCode() != 0) {
        return false;
    }

    int32_t granted = 0;
    return reply.readInt32(&granted) == OK && granted != 0;
}

static android::status_t read_pq_value(uint32_t transaction, const android::Parcel& request,
        int32_t* value) {
    using namespace android;

    if (!value) return BAD_VALUE;
    const auto pq = defaultServiceManager()->checkService(String16(u"PQ"));
    if (pq == nullptr) return NAME_NOT_FOUND;
    Parcel reply;
    status_t status = pq->transact(transaction, request, &reply);
    if (status != OK) return status;
    if (reply.readInt32(&status) != OK) return BAD_VALUE;
    return status == OK ? reply.readInt32(value) : status;
}

// The vendor PQ proxy reserves 48 bytes for each Parcel.
extern "C" android::status_t legacy_dp_get_tdshp_flag(void*, int32_t* flag) {
    constexpr uint32_t getTdshpFlag = android::IBinder::FIRST_CALL_TRANSACTION + 8;
    return read_pq_value(getTdshpFlag, android::Parcel{}, flag);
}

extern "C" android::status_t legacy_dp_get_mapped_tdshp_index(void*, int32_t* index,
        int32_t scene, int32_t level) {
    using namespace android;

    constexpr uint32_t getMappedTdshpIndex = IBinder::FIRST_CALL_TRANSACTION + 4;
    Parcel request;
    status_t status = request.writeInt32(scene);
    if (status != OK) return status;
    status = request.writeInt32(level);
    return status == OK ? read_pq_value(getMappedTdshpIndex, request, index) : status;
}
