/*
 * Copyright (C) 2016 The Android Open Source Project
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <hardware/thermal.h>

#ifndef THERMAL_SYSFS_ROOT
#define THERMAL_SYSFS_ROOT "/sys/devices/virtual/thermal"
#endif

/* Discover by driver type: zone numbering is not part of the kernel ABI. */
static const struct {
    const char *name;
    enum temperature_type type;
} sensors[] = {
    { "mtktscpu", DEVICE_TEMPERATURE_CPU },
    { "mtktsbattery", DEVICE_TEMPERATURE_BATTERY },
};

#define SENSOR_COUNT (sizeof(sensors) / sizeof(sensors[0]))

static FILE *open_attribute(const char *zone, const char *attribute)
{
    char path[PATH_MAX];
    int length = snprintf(path, sizeof(path), "%s/%s/%s", THERMAL_SYSFS_ROOT,
                          zone, attribute);
    if (length < 0 || (size_t)length >= sizeof(path))
        return NULL;
    return fopen(path, "re");
}

static bool read_number(const char *zone, const char *attribute, long *value)
{
    FILE *file = open_attribute(zone, attribute);
    if (!file)
        return false;
    bool valid = fscanf(file, "%ld", value) == 1;
    fclose(file);
    return valid && *value != -127000; /* MTK's unavailable-sensor value. */
}

static bool read_type(const char *zone, const char *attribute, char value[64])
{
    FILE *file = open_attribute(zone, attribute);
    if (!file)
        return false;
    bool valid = fscanf(file, "%63s", value) == 1;
    fclose(file);
    return valid;
}

static bool is_numbered_entry(const char *name, const char *prefix)
{
    size_t prefix_length = strlen(prefix);
    if (strncmp(name, prefix, prefix_length))
        return false;
    const char *suffix = name + prefix_length;
    if (!*suffix)
        return false;
    for (; *suffix; ++suffix) {
        if (!isdigit((unsigned char)*suffix))
            return false;
    }
    return true;
}

static void read_thresholds(const char *zone, temperature_t *temperature)
{
    char zone_path[PATH_MAX];
    int length = snprintf(zone_path, sizeof(zone_path), "%s/%s", THERMAL_SYSFS_ROOT, zone);
    if (length < 0 || (size_t)length >= sizeof(zone_path))
        return;

    DIR *directory = opendir(zone_path);
    if (!directory)
        return;

    const bool is_cpu = temperature->type == DEVICE_TEMPERATURE_CPU;
    const char *reset_type = is_cpu ? "mtktscpu-sysrst" : "mtktsbattery-sysrst";
    struct dirent *entry;
    while ((entry = readdir(directory))) {
        if (!is_numbered_entry(entry->d_name, "cdev"))
            continue;

        char attribute[PATH_MAX];
        char type[64];
        snprintf(attribute, sizeof(attribute), "%s/type", entry->d_name);
        if (!read_type(zone, attribute, type))
            continue;

        /* Report the active bindings. MTK exposes reset and CPU power limit
         * trips as "active", and multiple slots can share a cooling device. */
        bool is_reset = !strcmp(type, reset_type);
        if (!is_reset && !(is_cpu && is_numbered_entry(type, "cpu")))
            continue;
        long trip;
        snprintf(attribute, sizeof(attribute), "%s_trip_point", entry->d_name);
        if (!read_number(zone, attribute, &trip) || trip < 0)
            continue;
        long value;
        snprintf(attribute, sizeof(attribute), "trip_point_%ld_temp", trip);
        if (!read_number(zone, attribute, &value) || value <= 0)
            continue;

        float *threshold = is_reset ? &temperature->shutdown_threshold
                                    : &temperature->throttling_threshold;
        float degrees = value / 1000.0f;
        if (*threshold == UNKNOWN_TEMPERATURE || degrees < *threshold)
            *threshold = degrees;
    }
    closedir(directory);
}

static ssize_t get_temperatures(thermal_module_t *module, temperature_t *list, size_t size)
{
    (void)module;
    if (!list)
        return SENSOR_COUNT;

    for (size_t i = 0; i < SENSOR_COUNT && i < size; ++i) {
        list[i] = (temperature_t) {
            .name = sensors[i].name,
            .type = sensors[i].type,
            .current_value = UNKNOWN_TEMPERATURE,
            .throttling_threshold = UNKNOWN_TEMPERATURE,
            .shutdown_threshold = UNKNOWN_TEMPERATURE,
            .vr_throttling_threshold = UNKNOWN_TEMPERATURE,
        };
    }

    DIR *directory = opendir(THERMAL_SYSFS_ROOT);
    if (!directory)
        return -errno;

    struct dirent *entry;
    while ((entry = readdir(directory))) {
        char type[64];
        if (!is_numbered_entry(entry->d_name, "thermal_zone") ||
            !read_type(entry->d_name, "type", type))
            continue;
        for (size_t i = 0; i < SENSOR_COUNT && i < size; ++i) {
            if (strcmp(type, sensors[i].name))
                continue;
            long value;
            if (read_number(entry->d_name, "temp", &value))
                list[i].current_value = value / 1000.0f;
            read_thresholds(entry->d_name, &list[i]);
            break;
        }
    }
    closedir(directory);
    return SENSOR_COUNT;
}

static ssize_t get_cooling_devices(thermal_module_t *module, cooling_device_t *list, size_t size)
{
    (void)module;
    (void)list;
    (void)size;
    /* This board has no fan; MTK power-limit states are not fan RPM values. */
    return 0;
}

static struct hw_module_methods_t thermal_module_methods = {
    .open = NULL,
};

thermal_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = THERMAL_HARDWARE_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = THERMAL_HARDWARE_MODULE_ID,
        .name = "MTK CPU and battery thermal HAL",
        .author = "The LineageOS Project",
        .methods = &thermal_module_methods,
    },
    .getTemperatures = get_temperatures,
    .getCoolingDevices = get_cooling_devices,
};
