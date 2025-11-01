#ifndef NATIVEPEERCONNECTIONMANAGER_H
#define NATIVEPEERCONNECTIONMANAGER_H

#include "PeerConnectionManager.h"
#include <QSet>

// Avoid including libwebrtc headers in a Qt-moc processed header.
// We'll use a PImpl to keep native types in the .cpp only.

#ifdef NATIVE_WEBRTC_ENABLED
// Forward declaration of opaque native state to avoid including WebRTC headers.
struct WebRTCState;
#endif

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

    void onLocalAudioStateChanged(bool enabled, bool muted) override;
    void onLocalVideoStateChanged(bool enabled, bool muted) override;

private:
    QString m_meetingId;
    QString m_selfUserId;
    QJsonObject m_rtcConfig;

    // Local media state cache for track management
    bool m_localAudioEnabled = false;
    bool m_localAudioMuted = false;
    bool m_localVideoEnabled = false;
    bool m_localVideoMuted = false;

    // Track active peer sessions
    QSet<QString> m_activePeers;

#ifdef NATIVE_WEBRTC_ENABLED
    WebRTCState* m_native = nullptr;
#endif
};

#endif // NATIVEPEERCONNECTIONMANAGER_H