/*
 * Copyright (C) 2015 The CyanogenMod Project
 * Copyright (C) 2017 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.settings.doze;

import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.database.ContentObserver;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;
import android.os.Process;
import android.os.SystemClock;
import android.preference.PreferenceManager;
import android.provider.Settings;

import java.util.concurrent.TimeUnit;

public final class DozeService extends Service implements SensorEventListener {
    static final String HAND_WAVE = "gesture_hand_wave";
    static final String POCKET = "gesture_pocket";
    static final String PICK_UP = "gesture_pick_up";

    private static final long WAVE_MAX_NANOS = TimeUnit.SECONDS.toNanos(1);
    private static final long POCKET_MIN_NANOS = TimeUnit.SECONDS.toNanos(2);
    private static final long PULSE_INTERVAL_MS = 2500;
    private static final String PULSE_ACTION = "com.android.systemui.doze.pulse";

    private SensorManager mSensors;
    private Sensor mProximity;
    private Sensor mTilt;
    private PowerManager mPower;
    private SharedPreferences mPreferences;
    private long mNearSinceNanos = -1;
    private long mLastPulseMs = -PULSE_INTERVAL_MS;

    private final BroadcastReceiver mScreenReceiver = new BroadcastReceiver() {
        @Override
        public void onReceive(Context context, Intent intent) {
            updateListening();
        }
    };

    private final ContentObserver mAmbientObserver = new ContentObserver(
            new Handler(Looper.getMainLooper())) {
        @Override
        public void onChange(boolean selfChange) {
            updateListening();
        }
    };

    static boolean ambientDisplayEnabled(Context context) {
        return Settings.Secure.getInt(context.getContentResolver(), Settings.Secure.DOZE_ENABLED,
                1) != 0;
    }

    static void update(Context context) {
        SharedPreferences prefs = PreferenceManager.getDefaultSharedPreferences(context);
        Intent service = new Intent(context, DozeService.class);
        if (ambientDisplayEnabled(context) && gesturesEnabled(prefs)) {
            context.startServiceAsUser(service, Process.myUserHandle());
        } else {
            context.stopServiceAsUser(service, Process.myUserHandle());
        }
    }

    private static boolean gesturesEnabled(SharedPreferences prefs) {
        return prefs.getBoolean(HAND_WAVE, false) || prefs.getBoolean(POCKET, false)
                || prefs.getBoolean(PICK_UP, false);
    }

    public static final class BootReceiver extends BroadcastReceiver {
        @Override
        public void onReceive(Context context, Intent intent) {
            update(context);
        }
    }

    @Override
    public void onCreate() {
        super.onCreate();
        mSensors = getSystemService(SensorManager.class);
        mProximity = mSensors.getDefaultSensor(Sensor.TYPE_PROXIMITY, true);
        mTilt = mSensors.getDefaultSensor(Sensor.TYPE_TILT_DETECTOR, true);
        mPower = getSystemService(PowerManager.class);
        mPreferences = PreferenceManager.getDefaultSharedPreferences(this);

        IntentFilter filter = new IntentFilter(Intent.ACTION_SCREEN_ON);
        filter.addAction(Intent.ACTION_SCREEN_OFF);
        registerReceiver(mScreenReceiver, filter);
        getContentResolver().registerContentObserver(
                Settings.Secure.getUriFor(Settings.Secure.DOZE_ENABLED), false, mAmbientObserver);
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        updateListening();
        return START_STICKY;
    }

    private void updateListening() {
        mSensors.unregisterListener(this);
        mNearSinceNanos = -1;
        if (!ambientDisplayEnabled(this) || !gesturesEnabled(mPreferences)) {
            stopSelf();
            return;
        }
        if (mPower.isInteractive()) {
            return;
        }
        if (mProximity != null && (mPreferences.getBoolean(HAND_WAVE, false)
                || mPreferences.getBoolean(POCKET, false))) {
            mSensors.registerListener(this, mProximity, SensorManager.SENSOR_DELAY_NORMAL);
        }
        if (mTilt != null && mPreferences.getBoolean(PICK_UP, false)) {
            mSensors.registerListener(this, mTilt, SensorManager.SENSOR_DELAY_NORMAL);
        }
    }

    @Override
    public void onSensorChanged(SensorEvent event) {
        if (mPower.isInteractive()) {
            return;
        }
        if (event.sensor == mTilt && event.values[0] == 1) {
            pulse();
        } else if (event.sensor == mProximity) {
            if (event.values[0] < mProximity.getMaximumRange()) {
                if (mNearSinceNanos < 0) {
                    mNearSinceNanos = event.timestamp;
                }
            } else if (mNearSinceNanos >= 0) {
                long coveredNanos = event.timestamp - mNearSinceNanos;
                mNearSinceNanos = -1;
                if ((coveredNanos < WAVE_MAX_NANOS && mPreferences.getBoolean(HAND_WAVE, false))
                        || (coveredNanos >= POCKET_MIN_NANOS
                                && mPreferences.getBoolean(POCKET, false))) {
                    pulse();
                }
            }
        }
    }

    private void pulse() {
        long now = SystemClock.elapsedRealtime();
        if (now - mLastPulseMs >= PULSE_INTERVAL_MS) {
            mLastPulseMs = now;
            sendBroadcastAsUser(new Intent(PULSE_ACTION).setPackage("com.android.systemui"),
                    Process.myUserHandle());
        }
    }

    @Override
    public void onAccuracyChanged(Sensor sensor, int accuracy) {}

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onDestroy() {
        mSensors.unregisterListener(this);
        getContentResolver().unregisterContentObserver(mAmbientObserver);
        unregisterReceiver(mScreenReceiver);
        super.onDestroy();
    }
}
