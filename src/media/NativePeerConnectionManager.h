#ifndef NATIVEPEERCONNECTIONMANAGER_H
#define NATIVEPEERCONNECTIONMANAGER_H

#include "PeerConnectionManager.h"

// Native (libwebrtc) implementation skeleton. When native WebRTC is not
// enabled, this class behaves as a stub that generates placeholder SDP/ICE
// so the app compiles and the signaling flow remains testable.
class NativePeerConnectionManager : public PeerConnectionManager
{
    Q_OBJECT
public:
    explicit NativePeerConnectionManager(QObject *parent = nullptr);
    ~NativePeerConnectionManager() override;

    void initialize(const QString &meetingId,
                    const QString &selfUserId,
                    const QJsonObject &rtcConfig) override;

    void startPeerConnectionWith(const QString &remoteUserId) override;
    void closePeerConnectionWith(const QString &remoteUserId) override;

    void onRemoteOffer(const QString &fromUserId, const QJsonObject &sdp) override;
    void onRemoteAnswer(const QString &fromUserId, const QJsonObject &sdp) override;
    void onRemoteIceCandidate(const QString &fromUserId, const QJsonObject &candidate) override;

private:
    QString m_meetingId;
    QString m_selfUserId;
    QJsonObject m_rtcConfig;
};

#endif // NATIVEPEERCONNECTIONMANAGER_H