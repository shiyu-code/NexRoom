#include "NativePeerConnectionManager.h"

#include <QDateTime>
#include <QSet>
#include <QJsonArray>
#include <vector>
#include <map>
#include <string>

#ifdef NATIVE_WEBRTC_ENABLED
#include "media/webrtc_native_impl.h"
namespace {
static void on_offer_cb(const char* peer_id, const char* type, const char* sdp, void* user) {
    auto* self = static_cast<NativePeerConnectionManager*>(user);
    const QString toUser = QString::fromUtf8(peer_id);
    const QString typeStr = QString::fromUtf8(type);
    const QString sdpStr = QString::fromUtf8(sdp);
    QMetaObject::invokeMethod(self, [self, toUser, typeStr, sdpStr]{
        QJsonObject obj;
        obj["type"] = typeStr;
        obj["sdp"] = sdpStr;
        emit self->localOfferReady(toUser, obj);
    }, Qt::QueuedConnection);
}
static void on_answer_cb(const char* peer_id, const char* type, const char* sdp, void* user) {
    auto* self = static_cast<NativePeerConnectionManager*>(user);
    const QString toUser = QString::fromUtf8(peer_id);
    const QString typeStr = QString::fromUtf8(type);
    const QString sdpStr = QString::fromUtf8(sdp);
    QMetaObject::invokeMethod(self, [self, toUser, typeStr, sdpStr]{
        QJsonObject obj;
        obj["type"] = typeStr;
        obj["sdp"] = sdpStr;
        emit self->localAnswerReady(toUser, obj);
    }, Qt::QueuedConnection);
}
static void on_ice_cb(const char* peer_id, const char* sdp_mid, int mline_index, const char* candidate, void* user) {
    auto* self = static_cast<NativePeerConnectionManager*>(user);
    const QString toUser = QString::fromUtf8(peer_id);
    const QString midStr = QString::fromUtf8(sdp_mid);
    const QString candStr = QString::fromUtf8(candidate);
    QMetaObject::invokeMethod(self, [self, toUser, midStr, mline_index, candStr]{
        QJsonObject obj;
        obj["sdpMid"] = midStr;
        obj["sdpMLineIndex"] = mline_index;
        obj["candidate"] = candStr;
        emit self->localIceCandidateReady(toUser, obj);
    }, Qt::QueuedConnection);
}
static void on_track_added_cb(const char* peer_id, const char* kind, void* user) {
    auto* self = static_cast<NativePeerConnectionManager*>(user);
    const QString fromUser = QString::fromUtf8(peer_id);
    const QString kindStr = QString::fromUtf8(kind);
    QMetaObject::invokeMethod(self, [self, fromUser, kindStr]{
        emit self->remoteTrackAdded(fromUser, kindStr);
    }, Qt::QueuedConnection);
}
static void on_track_removed_cb(const char* peer_id, const char* kind, void* user) {
    auto* self = static_cast<NativePeerConnectionManager*>(user);
    const QString fromUser = QString::fromUtf8(peer_id);
    const QString kindStr = QString::fromUtf8(kind);
    QMetaObject::invokeMethod(self, [self, fromUser, kindStr]{
        emit self->remoteTrackRemoved(fromUser, kindStr);
    }, Qt::QueuedConnection);
}
} // namespace
#endif

NativePeerConnectionManager::NativePeerConnectionManager(QObject *parent)
    : PeerConnectionManager(parent)
{
}

NativePeerConnectionManager::~NativePeerConnectionManager() {
#ifdef NATIVE_WEBRTC_ENABLED
    if (m_native) {
        webrtc_shutdown(m_native);
        m_native = nullptr;
    }
#endif
}

void NativePeerConnectionManager::initialize(const QString &meetingId,
                                             const QString &selfUserId,
                                             const QJsonObject &rtcConfig)
{
    m_meetingId = meetingId;
    m_selfUserId = selfUserId;
    m_rtcConfig = rtcConfig;

    // Runtime hint about implementation mode
#ifdef NATIVE_WEBRTC_ENABLED
    qInfo() << "[WebRTC] Native mode enabled. Initializing C-API state.";
    // 防重复初始化：若已存在原生状态，直接返回，避免重复创建线程和堆对象
    if (m_native) {
        qWarning() << "[WebRTC] Native state already initialized. Skipping re-init.";
        return;
    }
    RtcConfig cfg;
    const auto iceServers = rtcConfig.value("iceServers").toArray();
    for (const auto& v : iceServers) {
        const auto obj = v.toObject();
        RtcIceServer s;
        for (const auto& urlv : obj.value("urls").toArray()) {
            s.urls.push_back(urlv.toString().toStdString());
        }
        s.username = obj.value("username").toString().toStdString();
        s.credential = obj.value("credential").toString().toStdString();
        cfg.servers.push_back(std::move(s));
    }
    m_native = webrtc_init(cfg);
    if (!m_native) {
        qWarning() << "[WebRTC] Failed to init native state";
    } else {
        webrtc_set_callbacks(m_native,
                             on_offer_cb,
                             on_answer_cb,
                             on_ice_cb,
                             on_track_added_cb,
                             on_track_removed_cb,
                             this);
        qInfo() << "[WebRTC] Native state initialized.";
    }
#else
    qInfo() << "[WebRTC] Stub mode active. No real media transport will occur.";
#endif
}

void NativePeerConnectionManager::startPeerConnectionWith(const QString &remoteUserId)
{
    if (remoteUserId.isEmpty()) {
        qWarning() << "[WebRTC] Invalid remote user id in startPeerConnectionWith";
        return;
    }
    // 防重复：若已存在活动连接，直接返回避免重复创建与重复发起 Offer
    if (m_activePeers.contains(remoteUserId)) {
        qInfo() << "[WebRTC] Peer already active, skip start:" << remoteUserId;
        return;
    }
    m_activePeers.insert(remoteUserId);
    // Stub behavior: emit a placeholder Offer so signaling path can be verified.
#ifndef NATIVE_WEBRTC_ENABLED
    QJsonObject offer;
    offer["type"] = "offer";
    offer["sdp"] = QString("stub-offer-sdp-%1").arg(QDateTime::currentMSecsSinceEpoch());
    offer["meetingId"] = m_meetingId;
    emit localOfferReady(remoteUserId, offer);
#else
    qInfo() << "[WebRTC] startPeerConnectionWith(" << remoteUserId << ")";
    if (!m_native) return;
    if (!webrtc_create_peer(m_native, remoteUserId.toStdString())) {
        qWarning() << "[WebRTC] Failed to create peer for" << remoteUserId;
        return;
    }
    if (m_localAudioEnabled) {
        webrtc_add_local_audio(m_native, remoteUserId.toStdString());
    }
    webrtc_create_offer(m_native, remoteUserId.toStdString());
#endif

    // TODO: If NATIVE_WEBRTC_ENABLED, actually create a real offer via libwebrtc
    // and emit localOfferReady when the SDP is ready. Also hook ICE callbacks to
    // emit localIceCandidateReady as candidates are gathered.
}

void NativePeerConnectionManager::closePeerConnectionWith(const QString &remoteUserId)
{
    Q_UNUSED(remoteUserId);
    m_activePeers.remove(remoteUserId);
    // TODO: Close and cleanup native peer connection when enabled.
}

void NativePeerConnectionManager::onRemoteOffer(const QString &fromUserId, const QJsonObject &sdp)
{
    Q_UNUSED(sdp);
#ifndef NATIVE_WEBRTC_ENABLED
    // Stub: immediately respond with a placeholder Answer.
    QJsonObject answer;
    answer["type"] = "answer";
    answer["sdp"] = QString("stub-answer-sdp-%1").arg(QDateTime::currentMSecsSinceEpoch());
    answer["meetingId"] = m_meetingId;
    emit localAnswerReady(fromUserId, answer);
#else
    qInfo() << "[WebRTC] onRemoteOffer from" << fromUserId;
    if (!m_native) return;
    const QString type = sdp.value("type").toString("offer");
    const QString sdpStr = sdp.value("sdp").toString();
    if (!webrtc_create_peer(m_native, fromUserId.toStdString())) return;
    if (m_localAudioEnabled) {
        webrtc_add_local_audio(m_native, fromUserId.toStdString());
    }
    if (!webrtc_set_remote_offer(m_native, fromUserId.toStdString(), type.toStdString(), sdpStr.toStdString())) return;
    webrtc_create_answer(m_native, fromUserId.toStdString());
#endif

    // TODO: If native enabled, set remote offer, create answer, set local desc,
    // then emit localAnswerReady.
}

void NativePeerConnectionManager::onRemoteAnswer(const QString &fromUserId, const QJsonObject &sdp)
{
    Q_UNUSED(fromUserId);
    Q_UNUSED(sdp);
    // If native enabled, set remote answer on the corresponding PC.
#ifdef NATIVE_WEBRTC_ENABLED
    if (!m_native) return;
    const QString type = sdp.value("type").toString("answer");
    const QString sdpStr = sdp.value("sdp").toString();
    webrtc_set_remote_answer(m_native, fromUserId.toStdString(), type.toStdString(), sdpStr.toStdString());
#endif
}

void NativePeerConnectionManager::onRemoteIceCandidate(const QString &fromUserId, const QJsonObject &candidate)
{
    Q_UNUSED(fromUserId);
    Q_UNUSED(candidate);
    // If native enabled, add ICE candidate to the corresponding PC.
#ifdef NATIVE_WEBRTC_ENABLED
    if (!m_native) return;
    std::string sdp_mid = candidate.value("sdpMid").toString().toStdString();
    int sdp_mline_index = candidate.value("sdpMLineIndex").toInt();
    std::string sdp = candidate.value("candidate").toString().toStdString();
    webrtc_add_ice_candidate(m_native, fromUserId.toStdString(), sdp_mid, sdp_mline_index, sdp);
#endif
}

void NativePeerConnectionManager::onLocalAudioStateChanged(bool enabled, bool muted)
{
    m_localAudioEnabled = enabled;
    m_localAudioMuted = muted;
#ifndef NATIVE_WEBRTC_ENABLED
    qInfo() << "[WebRTC] (stub) Local audio state changed: enabled=" << enabled << ", muted=" << muted;
    // In stub mode, nothing to attach; native mode will manage tracks.
#else
    qInfo() << "[WebRTC] Local audio state changed: enabled=" << enabled << ", muted=" << muted;
    if (!m_native) return;
    if (enabled && !muted) {
        for (auto &peerId : m_activePeers) {
            webrtc_add_local_audio(m_native, peerId.toStdString());
        }
    }
#endif
}

void NativePeerConnectionManager::onLocalVideoStateChanged(bool enabled, bool muted)
{
    m_localVideoEnabled = enabled;
    m_localVideoMuted = muted;
#ifndef NATIVE_WEBRTC_ENABLED
    qInfo() << "[WebRTC] (stub) Local video state changed: enabled=" << enabled << ", muted=" << muted;
#else
    qInfo() << "[WebRTC] Local video state changed: enabled=" << enabled << ", muted=" << muted;
    // TODO: manage video track in native mode similarly to audio
#endif
}

#if defined(NATIVE_WEBRTC_ENABLED)
// All direct libwebrtc usage moved to src/media/webrtc_native_impl.cpp
#endif // NATIVE_WEBRTC_ENABLED