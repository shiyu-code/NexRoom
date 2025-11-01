#ifndef PEERCONNECTIONMANAGER_H
#define PEERCONNECTIONMANAGER_H

#include <QObject>
#include <QJsonObject>
#include <QString>

// Abstract interface for managing peer connections. A concrete implementation
// (e.g., NativePeerConnectionManager powered by libwebrtc) will implement
// the actual SDP/ICE logic. The default stub emits placeholder data so that
// the rest of the application can be wired without native deps.
class PeerConnectionManager : public QObject
{
    Q_OBJECT
public:
    explicit PeerConnectionManager(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~PeerConnectionManager() {}

    // Optional global init before any peer connections
    virtual void initialize(const QString &meetingId,
                            const QString &selfUserId,
                            const QJsonObject &rtcConfig) = 0;

    // Lifecycle per remote peer
    virtual void startPeerConnectionWith(const QString &remoteUserId) = 0;
    virtual void closePeerConnectionWith(const QString &remoteUserId) = 0;

    // Signaling entry points
    virtual void onRemoteOffer(const QString &fromUserId, const QJsonObject &sdp) = 0;
    virtual void onRemoteAnswer(const QString &fromUserId, const QJsonObject &sdp) = 0;
    virtual void onRemoteIceCandidate(const QString &fromUserId, const QJsonObject &candidate) = 0;

    // Local media state notifications (default no-op). Native implementation
    // may add/remove tracks accordingly when libwebrtc is enabled.
    virtual void onLocalAudioStateChanged(bool enabled, bool muted) {}
    virtual void onLocalVideoStateChanged(bool enabled, bool muted) {}

signals:
    // Outgoing signaling events to be forwarded by the app’s signaling layer
    void localOfferReady(const QString &toUserId, const QJsonObject &sdp);
    void localAnswerReady(const QString &toUserId, const QJsonObject &sdp);
    void localIceCandidateReady(const QString &toUserId, const QJsonObject &candidate);

    // Media track notifications (to be connected to UI rendering later)
    void remoteTrackAdded(const QString &fromUserId, const QString &kind);
    void remoteTrackRemoved(const QString &fromUserId, const QString &kind);
};

#endif // PEERCONNECTIONMANAGER_H