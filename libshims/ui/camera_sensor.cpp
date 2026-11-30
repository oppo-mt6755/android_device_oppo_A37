// SPDX-License-Identifier: Apache-2.0

#include <aidl/android/frameworks/sensorservice/BnEventQueueCallback.h>
#include <aidl/android/frameworks/sensorservice/ISensorManager.h>
#include <aidl/sensors/convert.h>
#include <android-base/unique_fd.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android/sensor.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utils/Errors.h>
#include <utils/RefBase.h>
#include <utils/String16.h>
#include <utils/String8.h>

#include <cerrno>
#include <limits>
#include <map>
#include <mutex>
#include <utility>

struct ASensorEventQueue {
    ALooper* looper = nullptr;
};

namespace android {
namespace {

using aidl::android::frameworks::sensorservice::BnEventQueueCallback;
using aidl::android::frameworks::sensorservice::IEventQueue;
using aidl::android::frameworks::sensorservice::ISensorManager;
using aidl::android::hardware::sensors::Event;
using aidl::android::hardware::sensors::SensorInfo;
using aidl::android::hardware::sensors::SensorType;
using android::base::unique_fd;

std::shared_ptr<ISensorManager> sensorService() {
    return ISensorManager::fromBinder(ndk::SpAIBinder(AServiceManager_checkService(
            "android.frameworks.sensorservice.ISensorManager/default")));
}

class EventCallback final : public BnEventQueueCallback {
public:
    explicit EventCallback(unique_fd socket) : socket_(std::move(socket)) {}

    ndk::ScopedAStatus onEvent(const Event& event) override {
        sensors_event_t legacyEvent{};
        hardware::sensors::implementation::convertToSensorEvent(event, &legacyEvent);
        // The callback must return promptly even if the legacy camera is stalled.
        TEMP_FAILURE_RETRY(send(socket_.get(), &legacyEvent, sizeof(legacyEvent), MSG_NOSIGNAL));
        return ndk::ScopedAStatus::ok();
    }

private:
    unique_fd socket_;
};

} // namespace

// The vendor listener only passes Sensor pointers back to this shim. These
// types implement the 32-bit HAL1 symbols without loading private libsensor.
struct Sensor {
    int32_t handle;
};

class SensorEventQueue : public ASensorEventQueue, public RefBase {
public:
    SensorEventQueue(unique_fd socket, std::shared_ptr<IEventQueue> queue)
        : socket_(std::move(socket)), queue_(std::move(queue)) {}

    status_t enableSensor(const Sensor* sensor) const;
    status_t disableSensor(const Sensor* sensor) const;
    status_t setEventRate(const Sensor* sensor, int64_t periodNs) const;
    int getFd() const;
    ssize_t read(ASensorEvent* events, size_t count);

private:
    unique_fd socket_;
    std::shared_ptr<IEventQueue> queue_;
};

status_t SensorEventQueue::enableSensor(const Sensor* sensor) const {
    constexpr int64_t defaultPeriodNs = 200'000'000;
    return setEventRate(sensor, defaultPeriodNs);
}

status_t SensorEventQueue::disableSensor(const Sensor* sensor) const {
    if (!sensor) return BAD_VALUE;
    return queue_->disableSensor(sensor->handle).isOk() ? OK : INVALID_OPERATION;
}

status_t SensorEventQueue::setEventRate(const Sensor* sensor, int64_t periodNs) const {
    if (!sensor || periodNs < 0 || periodNs / 1000 > std::numeric_limits<int32_t>::max()) {
        return BAD_VALUE;
    }
    return queue_->enableSensor(sensor->handle, periodNs / 1000, 0).isOk() ? OK : INVALID_OPERATION;
}

int SensorEventQueue::getFd() const {
    return socket_.get();
}

ssize_t SensorEventQueue::read(ASensorEvent* events, size_t count) {
    static_assert(sizeof(ASensorEvent) == sizeof(sensors_event_t));
    size_t received = 0;
    while (received < count) {
        const ssize_t bytes = TEMP_FAILURE_RETRY(
                recv(socket_.get(), events + received, sizeof(*events), 0));
        if (bytes < 0) {
            if (received == 0 && errno != EAGAIN) return -errno;
            break;
        }
        if (bytes != static_cast<ssize_t>(sizeof(*events))) break;
        ++received;
    }
    return received;
}

class SensorManager {
public:
    static SensorManager& getInstanceForPackage(const String16& package);
    const Sensor* getDefaultSensor(int type);
    sp<SensorEventQueue> createEventQueue(String8 package, int mode);

private:
    std::mutex lock_;
    std::map<int32_t, Sensor> sensors_;
};

SensorManager& SensorManager::getInstanceForPackage(const String16&) {
    static SensorManager manager;
    return manager;
}

const Sensor* SensorManager::getDefaultSensor(int type) {
    auto service = sensorService();
    SensorInfo info;
    if (!service || !service->getDefaultSensor(static_cast<SensorType>(type), &info).isOk()) {
        return nullptr;
    }
    std::lock_guard lock(lock_);
    return &sensors_.try_emplace(info.sensorHandle, Sensor{info.sensorHandle}).first->second;
}

sp<SensorEventQueue> SensorManager::createEventQueue(String8, int mode) {
    if (mode != 0) return nullptr;
    auto service = sensorService();
    if (!service) return nullptr;

    int sockets[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, sockets) < 0) {
        return nullptr;
    }
    unique_fd input(sockets[0]);
    auto callback = ndk::SharedRefBase::make<EventCallback>(unique_fd(sockets[1]));
    ABinderProcess_startThreadPool();
    std::shared_ptr<IEventQueue> queue;
    if (!service->createEventQueue(callback, &queue).isOk() || !queue) return nullptr;
    return sp<SensorEventQueue>::make(std::move(input), std::move(queue));
}

} // namespace android
