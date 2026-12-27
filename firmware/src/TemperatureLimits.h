#pragma once

#include "StorageConstants.h"

namespace temperature {

constexpr int MIN_LIMIT = -50;
constexpr int MAX_LIMIT = 100;

// A single editable limit and the partner it must remain ordered against.
struct LimitTarget {
    const char* key;
    int defaultValue;
    const char* partnerKey;
    int partnerDefault;
    bool isLower;
};

inline LimitTarget heatingLowerTarget() {
    return {
        storage::keys::HOT_LOWER_LIMIT_KEY,
        storage::defaults::HOT_LOWER_LIMIT_DEFAULT,
        storage::keys::HOT_UPPER_LIMIT_KEY,
        storage::defaults::HOT_UPPER_LIMIT_DEFAULT,
        true,
    };
}

inline LimitTarget heatingUpperTarget() {
    return {
        storage::keys::HOT_UPPER_LIMIT_KEY,
        storage::defaults::HOT_UPPER_LIMIT_DEFAULT,
        storage::keys::HOT_LOWER_LIMIT_KEY,
        storage::defaults::HOT_LOWER_LIMIT_DEFAULT,
        false,
    };
}

inline LimitTarget coolingLowerTarget() {
    return {
        storage::keys::COLD_LOWER_LIMIT_KEY,
        storage::defaults::COLD_LOWER_LIMIT_DEFAULT,
        storage::keys::COLD_UPPER_LIMIT_KEY,
        storage::defaults::COLD_UPPER_LIMIT_DEFAULT,
        true,
    };
}

inline LimitTarget coolingUpperTarget() {
    return {
        storage::keys::COLD_UPPER_LIMIT_KEY,
        storage::defaults::COLD_UPPER_LIMIT_DEFAULT,
        storage::keys::COLD_LOWER_LIMIT_KEY,
        storage::defaults::COLD_LOWER_LIMIT_DEFAULT,
        false,
    };
}

inline bool isValidLimitPair(const int lower, const int upper) {
    return lower >= MIN_LIMIT && upper <= MAX_LIMIT && lower < upper;
}

inline bool isValidTargetPair(const LimitTarget& target, const int value, const int partner) {
    return target.isLower ? isValidLimitPair(value, partner) : isValidLimitPair(partner, value);
}

inline int clampLimit(const int value) {
    if (value < MIN_LIMIT) return MIN_LIMIT;
    if (value > MAX_LIMIT) return MAX_LIMIT;
    return value;
}

// Clamp a proposed value to the valid range and keep it on the correct side of
// its partner. Falls back to the target default if no valid value exists.
inline int clampLimitWithPartner(const int proposed, const LimitTarget& target, const int partner) {
    int value = clampLimit(proposed);
    if (target.isLower) {
        if (value >= partner) value = partner - 1;
    } else {
        if (value <= partner) value = partner + 1;
    }
    value = clampLimit(value);

    const int lower = target.isLower ? value : partner;
    const int upper = target.isLower ? partner : value;
    return isValidLimitPair(lower, upper) ? value : target.defaultValue;
}

}  // namespace temperature
