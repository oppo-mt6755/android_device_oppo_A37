#pragma once

#include <android/hardware/radio/1.4/types.h>

#include <cstdint>
#include <sstream>
#include <string_view>
#include <vector>

namespace radio_compat {
namespace V1_0 = ::android::hardware::radio::V1_0;
namespace V1_4 = ::android::hardware::radio::V1_4;
using ::android::hardware::hidl_string;
using ::android::hardware::hidl_vec;

inline constexpr const char* kProtocols[] = {"IP", "IPV6", "IPV4V6", "PPP", "NON-IP", "UNSTRUCTURED"};

inline const char* legacyProtocol(V1_4::PdpProtocolType protocol) {
    size_t index = static_cast<size_t>(protocol);
    return index < std::size(kProtocols) ? kProtocols[index] : "";
}

inline V1_4::PdpProtocolType protocolFromLegacy(std::string_view protocol) {
    for (size_t i = 0; i < std::size(kProtocols); ++i) {
        if (protocol == kProtocols[i]) return static_cast<V1_4::PdpProtocolType>(i);
    }
    return V1_4::PdpProtocolType::UNKNOWN;
}

inline V1_0::DataProfileInfo legacyDataProfile(const V1_4::DataProfileInfo& profile) {
    return {
        .profileId = profile.profileId,
        .apn = profile.apn,
        .protocol = legacyProtocol(profile.protocol),
        .roamingProtocol = legacyProtocol(profile.roamingProtocol),
        .authType = profile.authType,
        .user = profile.user,
        .password = profile.password,
        .type = profile.type,
        .maxConnsTime = profile.maxConnsTime,
        .maxConns = profile.maxConns,
        .waitTime = profile.waitTime,
        .enabled = profile.enabled,
        .supportedApnTypesBitmap = profile.supportedApnTypesBitmap,
        .bearerBitmap = profile.bearerBitmap,
        .mtu = profile.mtu,
        .mvnoType = V1_0::MvnoType::NONE,
        .mvnoMatchData = {},
    };
}

inline hidl_vec<hidl_string> splitAddresses(const hidl_string& addressList) {
    std::istringstream input(addressList.c_str());
    std::vector<hidl_string> fields;
    std::string address;
    while (input >> address) fields.emplace_back(address);
    return hidl_vec<hidl_string>(fields);
}

inline V1_4::SetupDataCallResult dataCallResult(const V1_0::SetupDataCallResult& result) {
    return {
        .cause = static_cast<V1_4::DataCallFailCause>(result.status),
        .suggestedRetryTime = result.suggestedRetryTime,
        .cid = result.cid,
        .active = static_cast<V1_4::DataConnActiveStatus>(result.active),
        .type = protocolFromLegacy(result.type.c_str()),
        .ifname = result.ifname,
        .addresses = splitAddresses(result.addresses),
        .dnses = splitAddresses(result.dnses),
        .gateways = splitAddresses(result.gateways),
        .pcscf = splitAddresses(result.pcscf),
        .mtu = result.mtu,
    };
}
}  // namespace radio_compat

namespace radio_compat {
namespace V1_2 = ::android::hardware::radio::V1_2;

inline V1_2::CellIdentity cellIdentity(const V1_0::CellIdentity& cell) {
    V1_2::CellIdentity result{};
    result.cellInfoType = cell.cellInfoType;
    if (cell.cellIdentityGsm.size() != 0) result.cellIdentityGsm = {{cell.cellIdentityGsm[0], {}}};
    if (cell.cellIdentityWcdma.size() != 0) result.cellIdentityWcdma = {{cell.cellIdentityWcdma[0], {}}};
    if (cell.cellIdentityCdma.size() != 0) result.cellIdentityCdma = {{cell.cellIdentityCdma[0], {}}};
    if (cell.cellIdentityLte.size() != 0) {
        result.cellIdentityLte = {{cell.cellIdentityLte[0], {}, INT32_MAX}};
    }
    if (cell.cellIdentityTdscdma.size() != 0) {
        result.cellIdentityTdscdma = {{cell.cellIdentityTdscdma[0], INT32_MAX, {}}};
    }
    return result;
}

inline V1_4::SignalStrength signalStrength(const V1_0::SignalStrength& strength) {
    return {
        .gsm = strength.gw,
        .cdma = strength.cdma,
        .evdo = strength.evdo,
        .lte = strength.lte,
        .tdscdma = {INT32_MAX, INT32_MAX, strength.tdScdma.rscp},
        .wcdma = {{INT32_MAX, INT32_MAX}, INT32_MAX, INT32_MAX},
        .nr = {INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX},
    };
}

inline hidl_vec<V1_4::SetupDataCallResult> dataCallList(
        const hidl_vec<V1_0::SetupDataCallResult>& list) {
    hidl_vec<V1_4::SetupDataCallResult> result;
    result.resize(list.size());
    for (size_t i = 0; i < list.size(); ++i) result[i] = dataCallResult(list[i]);
    return result;
}

inline V1_0::RadioTechnology radioTechnology(V1_2::AccessNetwork network) {
    using V1_0::RadioTechnology;
    switch (network) {
        case V1_2::AccessNetwork::GERAN: return RadioTechnology::GSM;
        case V1_2::AccessNetwork::UTRAN: return RadioTechnology::UMTS;
        case V1_2::AccessNetwork::EUTRAN: return RadioTechnology::LTE;
        case V1_2::AccessNetwork::CDMA2000: return RadioTechnology::ONE_X_RTT;
        case V1_2::AccessNetwork::IWLAN: return RadioTechnology::IWLAN;
        default: return RadioTechnology::UNKNOWN;
    }
}

constexpr uint32_t raf(V1_4::RadioAccessFamily value) {
    return static_cast<uint32_t>(value);
}
inline constexpr uint32_t kGsm = raf(V1_4::RadioAccessFamily::GSM) |
        raf(V1_4::RadioAccessFamily::GPRS) | raf(V1_4::RadioAccessFamily::EDGE);
inline constexpr uint32_t kWcdma = raf(V1_4::RadioAccessFamily::UMTS) |
        raf(V1_4::RadioAccessFamily::HSDPA) | raf(V1_4::RadioAccessFamily::HSUPA) |
        raf(V1_4::RadioAccessFamily::HSPA) | raf(V1_4::RadioAccessFamily::HSPAP);
inline constexpr uint32_t kLte = raf(V1_4::RadioAccessFamily::LTE) |
        raf(V1_4::RadioAccessFamily::LTE_CA);
inline constexpr uint32_t kTdscdma = raf(V1_4::RadioAccessFamily::TD_SCDMA);
inline constexpr uint32_t kCdma = raf(V1_4::RadioAccessFamily::IS95A) |
        raf(V1_4::RadioAccessFamily::IS95B) | raf(V1_4::RadioAccessFamily::ONE_X_RTT);
inline constexpr uint32_t kEvdo = raf(V1_4::RadioAccessFamily::EVDO_0) |
        raf(V1_4::RadioAccessFamily::EVDO_A) | raf(V1_4::RadioAccessFamily::EVDO_B) |
        raf(V1_4::RadioAccessFamily::EHRPD);
inline constexpr uint32_t kPreferredModes[] = {
    kGsm | kWcdma,
    kGsm,
    kWcdma,
    kGsm | kWcdma,
    kCdma | kEvdo,
    kCdma,
    kEvdo,
    kGsm | kWcdma | kCdma | kEvdo,
    kLte | kCdma | kEvdo,
    kLte | kGsm | kWcdma,
    kLte | kGsm | kWcdma | kCdma | kEvdo,
    kLte,
    kLte | kWcdma,
    kTdscdma,
    kTdscdma | kWcdma,
    kTdscdma | kLte,
    kTdscdma | kGsm,
    kTdscdma | kGsm | kLte,
    kTdscdma | kGsm | kWcdma,
    kTdscdma | kWcdma | kLte,
    kTdscdma | kGsm | kWcdma | kLte,
    kTdscdma | kGsm | kWcdma | kCdma | kEvdo,
    kTdscdma | kGsm | kWcdma | kCdma | kEvdo | kLte,
};

inline int preferredMode(uint32_t bitmap) {
    for (uint32_t family : {kGsm, kWcdma, kLte, kCdma, kEvdo}) {
        if (bitmap & family) bitmap |= family;
    }
    for (size_t mode = 0; mode < std::size(kPreferredModes); ++mode) {
        if (bitmap == kPreferredModes[mode]) return static_cast<int>(mode);
    }
    return -1;
}

inline uint32_t preferredBitmap(int mode) {
    return mode >= 0 && static_cast<size_t>(mode) < std::size(kPreferredModes)
            ? kPreferredModes[mode] : 0;
}
}  // namespace radio_compat
