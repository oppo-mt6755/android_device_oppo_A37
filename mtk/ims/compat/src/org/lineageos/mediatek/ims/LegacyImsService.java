/* SPDX-License-Identifier: Apache-2.0 */
package org.lineageos.mediatek.ims;

import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.os.IBinder;
import android.os.Message;
import android.os.RemoteException;
import android.os.ServiceManager;
import android.os.SystemProperties;
import android.telephony.ims.ImsCallProfile;
import android.telephony.ims.compat.ImsService;
import android.telephony.ims.compat.feature.ImsFeature;

import com.android.ims.internal.IImsCallSession;
import com.android.ims.internal.IImsConfig;
import com.android.ims.internal.IImsEcbm;
import com.android.ims.internal.IImsFeatureStatusCallback;
import com.android.ims.internal.IImsMMTelFeature;
import com.android.ims.internal.IImsMultiEndpoint;
import com.android.ims.internal.IImsRcsFeature;
import com.android.ims.internal.IImsRegistrationListener;
import com.android.ims.internal.IImsService;
import com.android.ims.internal.IImsServiceController;
import com.android.ims.internal.IImsUt;

/** Exposes MTK's system Binder service through Android's compat MMTEL interface. */
public final class LegacyImsService extends Service {
    private static final int MMTEL_SERVICE_CLASS = 1;

    private static IImsService legacy() throws RemoteException {
        IBinder binder = ServiceManager.checkService("ims");
        if (binder == null) throw new RemoteException("MTK IMS is starting");
        return IImsService.Stub.asInterface(binder);
    }

    private final IImsServiceController mController = new IImsServiceController.Stub() {
        @Override
        public IImsMMTelFeature createEmergencyMMTelFeature(int slotId) {
            return null;
        }

        @Override
        public IImsMMTelFeature createMMTelFeature(int slotId) {
            return new MmTelFeature(slotId);
        }

        @Override
        public IImsRcsFeature createRcsFeature(int slotId) {
            return null;
        }

        @Override
        public void removeImsFeature(int slotId, int featureType) {}

        @Override
        public void addFeatureStatusCallback(int slotId, int featureType,
                IImsFeatureStatusCallback callback) throws RemoteException {
            if (featureType == ImsFeature.MMTEL && callback != null) {
                callback.notifyImsFeatureStatus(ServiceManager.checkService("ims") == null
                        ? ImsFeature.STATE_INITIALIZING : ImsFeature.STATE_READY);
            }
        }

        @Override
        public void removeFeatureStatusCallback(int slotId, int featureType,
                IImsFeatureStatusCallback callback) {}
    };

    @Override
    public IBinder onBind(Intent intent) {
        return intent != null && ImsService.SERVICE_INTERFACE.equals(intent.getAction())
                ? mController.asBinder() : null;
    }

    private static final class MmTelFeature extends IImsMMTelFeature.Stub {
        private final int mSlotId;
        private volatile int mSessionId = -1;

        MmTelFeature(int slotId) {
            mSlotId = slotId;
        }

        @Override
        public int startSession(PendingIntent intent, IImsRegistrationListener listener)
                throws RemoteException {
            mSessionId = legacy().open(mSlotId, MMTEL_SERVICE_CLASS, intent, listener);
            return mSessionId;
        }

        @Override
        public void endSession(int sessionId) throws RemoteException {
            legacy().close(sessionId);
            if (mSessionId == sessionId) mSessionId = -1;
        }

        @Override
        public boolean isConnected(int serviceClass, int callType) throws RemoteException {
            return mSessionId >= 0 && legacy().isConnected(mSessionId, serviceClass, callType);
        }

        @Override
        public boolean isOpened() throws RemoteException {
            return mSessionId >= 0 && legacy().isOpened(mSessionId);
        }

        @Override
        public int getFeatureStatus() {
            return ServiceManager.checkService("ims") == null
                    ? ImsFeature.STATE_INITIALIZING : ImsFeature.STATE_READY;
        }

        @Override
        public void addRegistrationListener(IImsRegistrationListener listener)
                throws RemoteException {
            legacy().addRegistrationListener(mSlotId, MMTEL_SERVICE_CLASS, listener);
        }

        @Override
        public void removeRegistrationListener(IImsRegistrationListener listener) {
            // The legacy service drops dead registration listeners itself.
        }

        @Override
        public ImsCallProfile createCallProfile(int sessionId, int serviceType, int callType)
                throws RemoteException {
            return legacy().createCallProfile(sessionId, serviceType, callType);
        }

        @Override
        public IImsCallSession createCallSession(int sessionId, ImsCallProfile profile)
                throws RemoteException {
            return legacy().createCallSession(sessionId, profile, null);
        }

        @Override
        public IImsCallSession getPendingCallSession(int sessionId, String callId)
                throws RemoteException {
            return legacy().getPendingCallSession(sessionId, callId);
        }

        @Override
        public IImsUt getUtInterface() throws RemoteException {
            return mSessionId >= 0 ? legacy().getUtInterface(mSessionId) : null;
        }

        @Override
        public IImsConfig getConfigInterface() throws RemoteException {
            return legacy().getConfigInterface(mSlotId);
        }

        @Override
        public void turnOnIms() throws RemoteException {
            if (isMainSlot()) legacy().turnOnIms(mSlotId);
        }

        @Override
        public void turnOffIms() throws RemoteException {
            if (isMainSlot()) legacy().turnOffIms(mSlotId);
        }

        @Override
        public IImsEcbm getEcbmInterface() throws RemoteException {
            return mSessionId >= 0 ? legacy().getEcbmInterface(mSessionId) : null;
        }

        @Override
        public void setUiTTYMode(int mode, Message onComplete) throws RemoteException {
            if (mSessionId >= 0) legacy().setUiTTYMode(mSessionId, mode, onComplete);
        }

        @Override
        public IImsMultiEndpoint getMultiEndpointInterface() throws RemoteException {
            return mSessionId >= 0 ? legacy().getMultiEndpointInterface(mSessionId) : null;
        }

        private boolean isMainSlot() {
            return mSlotId + 1 == SystemProperties.getInt("persist.radio.simswitch", 1);
        }
    }
}
