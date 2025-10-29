#include "NativePeerConnectionManager.h"

#include <QDateTime>

// When libwebrtc is integrated, include the necessary headers conditionally:
// #if defined(NATIVE_WEBRTC_ENABLED)
// #include <api/peer_connection_interface.h>
// #include <api/create_peerconnection_factory.h>
// ...
// #endif

NativePeerConnectionManager::NativePeerConnectionManager(QObject *parent)
    : PeerConnectionManager(parent)
{
}

NativePeerConnectionManager::~NativePeerConnectionManager() = default;

void NativePeerConnectionManager::initialize(const QString &meetingId,
                                             const QString &selfUserId,
                                             const QJsonObject &rtcConfig)
{
    m_meetingId = meetingId;
    m_selfUserId = selfUserId;
    m_rtcConfig = rtcConfig;

    // Runtime hint about implementation mode
#ifdef NATIVE_WEBRTC_ENABLED
    qInfo() << "[WebRTC] Native mode enabled. Initializing PC factory (pending integration).";
    // TODO: If NATIVE_WEBRTC_ENABLED, construct PC factory and set RTC config.
#else
    qInfo() << "[WebRTC] Stub mode active. No real media transport will occur.";
#endif
}

void NativePeerConnectionManager::startPeerConnectionWith(const QString &remoteUserId)
{
    // Stub behavior: emit a placeholder Offer so signaling path can be verified.
#ifndef NATIVE_WEBRTC_ENABLED
    QJsonObject offer;
    offer["type"] = "offer";
    offer["sdp"] = QString("stub-offer-sdp-%1").arg(QDateTime::currentMSecsSinceEpoch());
    offer["meetingId"] = m_meetingId;
    emit localOfferReady(remoteUserId, offer);
#else
    qInfo() << "[WebRTC] startPeerConnectionWith(" << remoteUserId << ") called.";
    // TODO: Create PeerConnection, add local tracks, create offer asynchronously,
    // then emit localOfferReady(remoteUserId, sdpObj) when ready.
#endif

    // TODO: If NATIVE_WEBRTC_ENABLED, actually create a real offer via libwebrtc
    // and emit localOfferReady when the SDP is ready. Also hook ICE callbacks to
    // emit localIceCandidateReady as candidates are gathered.
}

void NativePeerConnectionManager::closePeerConnectionWith(const QString &remoteUserId)
{
    Q_UNUSED(remoteUserId);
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
    // TODO: Set remote desc, create answer, set local desc, emit localAnswerReady
#endif

    // TODO: If native enabled, set remote offer, create answer, set local desc,
    // then emit localAnswerReady.
}

void NativePeerConnectionManager::onRemoteAnswer(const QString &fromUserId, const QJsonObject &sdp)
{
    Q_UNUSED(fromUserId);
    Q_UNUSED(sdp);
    // TODO: If native enabled, set remote answer on the corresponding PC.
}

void NativePeerConnectionManager::onRemoteIceCandidate(const QString &fromUserId, const QJsonObject &candidate)
{
    Q_UNUSED(fromUserId);
    Q_UNUSED(candidate);
    // TODO: If native enabled, add ICE candidate to the corresponding PC.
}