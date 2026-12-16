/*
 * Copyright (C) 2015 The CyanogenMod Project
 * Copyright (C) 2017 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.doze;

import android.hardware.Sensor;
import android.hardware.SensorManager;
import android.os.Bundle;
import android.preference.PreferenceActivity;
import android.preference.PreferenceScreen;
import android.preference.SwitchPreference;
import android.provider.Settings;

public final class DozeSettingsActivity extends PreferenceActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        PreferenceScreen screen = getPreferenceManager().createPreferenceScreen(this);
        setPreferenceScreen(screen);

        SwitchPreference ambient = new SwitchPreference(this);
        ambient.setKey(Settings.Secure.DOZE_ENABLED);
        ambient.setTitle(R.string.ambient_display);
        ambient.setSummary(R.string.ambient_display_summary);
        ambient.setPersistent(false);
        ambient.setChecked(DozeService.ambientDisplayEnabled(this));
        ambient.setOnPreferenceChangeListener((preference, value) -> {
            boolean enabled = (boolean) value;
            if (!Settings.Secure.putInt(getContentResolver(), Settings.Secure.DOZE_ENABLED,
                    enabled ? 1 : 0)) {
                return false;
            }
            DozeService.update(this);
            return true;
        });
        screen.addPreference(ambient);

        SensorManager sensors = getSystemService(SensorManager.class);
        if (sensors.getDefaultSensor(Sensor.TYPE_PROXIMITY, true) != null) {
            addGesture(screen, DozeService.HAND_WAVE, R.string.hand_wave,
                    R.string.hand_wave_summary);
            addGesture(screen, DozeService.POCKET, R.string.pocket, R.string.pocket_summary);
        }
        if (sensors.getDefaultSensor(Sensor.TYPE_TILT_DETECTOR, true) != null) {
            addGesture(screen, DozeService.PICK_UP, R.string.pick_up, R.string.pick_up_summary);
        }
    }

    private void addGesture(PreferenceScreen screen, String key, int title, int summary) {
        SwitchPreference preference = new SwitchPreference(this);
        preference.setKey(key);
        preference.setTitle(title);
        preference.setSummary(summary);
        preference.setDefaultValue(false);
        screen.addPreference(preference);
        preference.setDependency(Settings.Secure.DOZE_ENABLED);
        preference.setOnPreferenceClickListener(ignored -> {
            DozeService.update(this);
            return true;
        });
    }
}
