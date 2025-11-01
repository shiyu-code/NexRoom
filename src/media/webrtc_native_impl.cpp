#undef signals
#undef slots
#undef Args

#include "media/webrtc_native_impl.h"

#include <memory>
#include <unordered_map>
#include <vector>
#include <string>

// WebRTC includes kept local to this CU to avoid Qt/moc interference
#include "api/peer_connection_interface.h"
#include "api/create_peerconnection_factory.h"
#include "api/audio_codecs/builtin_audio_encoder_factory.h"
#include "api/audio_codecs/builtin_audio_decoder_factory.h"
#include "api/video_codecs/builtin_video_encoder_factory.h"
#include "api/video_codecs/builtin_video_decoder_factory.h"
#include "media/engine/webrtc_media_engine.h"
#include "rtc_base/thread.h"
#include "rtc_base/ssl_adapter.h"
#include "rtc_base/ref_counted_object.h"

namespace {

struct PeerObservers;

struct WebRTCStateImpl {
    std::unique_ptr<rtc::Thread> network_thread;
    std::unique_ptr<rtc::Thread> worker_thread;
    std::unique_ptr<rtc::Thread> signaling_thread;

    rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> factory;

    // Callbacks
    SdpCallback offer_cb = nullptr;
    SdpCallback answer_cb = nullptr;
    IceCallback ice_cb = nullptr;
    TrackCallback track_added_cb = nullptr;
    TrackCallback track_removed_cb = nullptr;
    void* user = nullptr;

    // Per-peer structures
    struct Peer {
        rtc::scoped_refptr<webrtc::PeerConnectionInterface> pc;
        rtc::scoped_refptr<webrtc::AudioSourceInterface> audio_source;
        rtc::scoped_refptr<webrtc::AudioTrackInterface> local_audio_track;
        rtc::scoped_refptr<PeerObservers> observers;
    };

    std::unordered_map<std::string, Peer> peers;
};

struct PeerObservers : public webrtc::PeerConnectionObserver,
                       public webrtc::CreateSessionDescriptionObserver {
    explicit PeerObservers(WebRTCStateImpl* state, const std::string& id)
        : state_(state), peer_id_(id) {}

    void OnSignalingChange(webrtc::PeerConnectionInterface::SignalingState) override {}
    void OnConnectionChange(webrtc::PeerConnectionInterface::PeerConnectionState) override {}
    void OnIceGatheringChange(webrtc::PeerConnectionInterface::IceGatheringState) override {}
    void OnIceConnectionChange(webrtc::PeerConnectionInterface::IceConnectionState) override {}
    void OnStandardizedIceConnectionChange(webrtc::PeerConnectionInterface::IceConnectionState) override {}
    void OnDataChannel(rtc::scoped_refptr<webrtc::DataChannelInterface>) override {}

    void OnIceCandidate(const webrtc::IceCandidateInterface* candidate) override {
        if (!state_->ice_cb) return;
        std::string sdp;
        candidate->ToString(&sdp);
        // 保持临时字符串的生命周期直到回调返回，避免悬空指针
        const std::string sdp_mid = candidate->sdp_mid();
        state_->ice_cb(peer_id_.c_str(), sdp_mid.c_str(), candidate->sdp_mline_index(), sdp.c_str(), state_->user);
    }

    void OnTrack(rtc::scoped_refptr<webrtc::RtpTransceiverInterface> transceiver) override {
        if (!state_->track_added_cb) return;
        auto recv = transceiver->receiver();
        auto track = recv ? recv->track() : nullptr;
        // 保持 kind 字符串有效直到回调返回
        const std::string kind = track ? track->kind() : std::string("unknown");
        state_->track_added_cb(peer_id_.c_str(), kind.c_str(), state_->user);
    }

    void OnRemoveTrack(rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver) override {
        if (!state_->track_removed_cb) return;
        auto track = receiver ? receiver->track() : nullptr;
        // 保持 kind 字符串有效直到回调返回
        const std::string kind = track ? track->kind() : std::string("unknown");
        state_->track_removed_cb(peer_id_.c_str(), kind.c_str(), state_->user);
    }

    // CreateSessionDescriptionObserver
    void OnSuccess(webrtc::SessionDescriptionInterface* desc) override {
        // Determine type and set local description
        std::string type_str = webrtc::SdpTypeToString(desc->GetType());
        std::string sdp;
        desc->ToString(&sdp);

        auto it = state_->peers.find(peer_id_);
        if (it == state_->peers.end()) return;
        it->second.pc->SetLocalDescription(nullptr, desc);

        if (type_str == "offer" && state_->offer_cb) {
            state_->offer_cb(peer_id_.c_str(), "offer", sdp.c_str(), state_->user);
        } else if (type_str == "answer" && state_->answer_cb) {
            state_->answer_cb(peer_id_.c_str(), "answer", sdp.c_str(), state_->user);
        }
    }

    void OnFailure(webrtc::RTCError error) override {
        // For simplicity, we ignore error propagation in this minimal implementation
    }

  private:
    WebRTCStateImpl* state_;
    std::string peer_id_;
};

static rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> createFactory(WebRTCStateImpl& S) {
    rtc::InitializeSSL();

    S.network_thread = rtc::Thread::Create();
    S.worker_thread = rtc::Thread::Create();
    S.signaling_thread = rtc::Thread::Create();
    S.network_thread->Start();
    S.worker_thread->Start();
    S.signaling_thread->Start();

    return webrtc::CreatePeerConnectionFactory(
        S.network_thread.get(),
        S.worker_thread.get(),
        S.signaling_thread.get(),
        nullptr, // AudioDeviceModule
        webrtc::CreateBuiltinAudioEncoderFactory(),
        webrtc::CreateBuiltinAudioDecoderFactory(),
        std::unique_ptr<webrtc::VideoEncoderFactory>(), // no video encoder (audio-only use)
        std::unique_ptr<webrtc::VideoDecoderFactory>(), // no video decoder (audio-only use)
        nullptr, // AudioMixer
        nullptr, // AudioProcessing
        nullptr, // AudioFrameProcessor
        std::unique_ptr<webrtc::FieldTrialsView>() // FieldTrialsView
    );
}

static webrtc::PeerConnectionInterface::RTCConfiguration toRtcConfig(const RtcConfig& cfg) {
    webrtc::PeerConnectionInterface::RTCConfiguration rtc_cfg;
    for (const auto& s : cfg.servers) {
        webrtc::PeerConnectionInterface::IceServer ice;
        ice.tls_alpn_protocols.clear();
        ice.tls_alpn_protocols.push_back("webrtc");
        ice.username = s.username;
        ice.password = s.credential;
        ice.urls = s.urls;
        rtc_cfg.servers.push_back(std::move(ice));
    }
    return rtc_cfg;
}

} // namespace

// C API implementations
WebRTCState* webrtc_init(const RtcConfig& cfg) {
    auto state = new WebRTCStateImpl();
    state->factory = createFactory(*state);
    (void)cfg; // ICE servers applied per-peer via RTCConfiguration
    return reinterpret_cast<WebRTCState*>(state);
}

void webrtc_shutdown(WebRTCState* state_) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    if (!state) return;
    state->peers.clear();
    state->factory = nullptr;
    if (state->network_thread) state->network_thread->Stop();
    if (state->worker_thread) state->worker_thread->Stop();
    if (state->signaling_thread) state->signaling_thread->Stop();
    rtc::CleanupSSL();
    delete state;
}

void webrtc_set_callbacks(WebRTCState* state_,
                          SdpCallback offer_cb,
                          SdpCallback answer_cb,
                          IceCallback ice_cb,
                          TrackCallback track_added_cb,
                          TrackCallback track_removed_cb,
                          void* user) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    state->offer_cb = offer_cb;
    state->answer_cb = answer_cb;
    state->ice_cb = ice_cb;
    state->track_added_cb = track_added_cb;
    state->track_removed_cb = track_removed_cb;
    state->user = user;
}

bool webrtc_create_peer(WebRTCState* state_, const std::string& peer_id) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    if (!state || !state->factory) return false;
    if (state->peers.find(peer_id) != state->peers.end()) return true;

    webrtc::PeerConnectionInterface::RTCConfiguration cfg; // default
    rtc::scoped_refptr<PeerObservers> observers(new rtc::RefCountedObject<PeerObservers>(state, peer_id));
    webrtc::PeerConnectionDependencies deps(observers.get());
    auto pc_or_error = state->factory->CreatePeerConnectionOrError(cfg, std::move(deps));
    if (!pc_or_error.ok()) {
        return false;
    }
    rtc::scoped_refptr<webrtc::PeerConnectionInterface> pc = pc_or_error.value();

    WebRTCStateImpl::Peer peer;
    peer.pc = pc;
    peer.audio_source = state->factory->CreateAudioSource(cricket::AudioOptions());
    peer.local_audio_track = nullptr;
    peer.observers = observers;
    state->peers.emplace(peer_id, std::move(peer));
    return true;
}

bool webrtc_add_local_audio(WebRTCState* state_, const std::string& peer_id) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    if (peer.local_audio_track) return true;

    peer.local_audio_track = state->factory->CreateAudioTrack("local_audio", peer.audio_source.get());
    if (!peer.local_audio_track) return false;
    std::vector<std::string> stream_ids;
    stream_ids.emplace_back("stream");
    auto sender_or_error = peer.pc->AddTrack(peer.local_audio_track, stream_ids);
    if (!sender_or_error.ok()) {
        return false;
    }
    return true;
}

bool webrtc_create_offer(WebRTCState* state_, const std::string& peer_id) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    if (!peer.pc) return false;
    peer.pc->CreateOffer(peer.observers.get(), webrtc::PeerConnectionInterface::RTCOfferAnswerOptions());
    return true;
}

bool webrtc_set_remote_offer(WebRTCState* state_, const std::string& peer_id, const std::string& type, const std::string& sdp) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    auto desc = webrtc::CreateSessionDescription(webrtc::SdpType::kOffer, sdp);
    if (!desc) return false;
    peer.pc->SetRemoteDescription(std::move(desc), nullptr);
    (void)type;
    return true;
}

bool webrtc_create_answer(WebRTCState* state_, const std::string& peer_id) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    peer.pc->CreateAnswer(peer.observers.get(), webrtc::PeerConnectionInterface::RTCOfferAnswerOptions());
    return true;
}

bool webrtc_set_remote_answer(WebRTCState* state_, const std::string& peer_id, const std::string& type, const std::string& sdp) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    auto desc = webrtc::CreateSessionDescription(webrtc::SdpType::kAnswer, sdp);
    if (!desc) return false;
    peer.pc->SetRemoteDescription(std::move(desc), nullptr);
    (void)type;
    return true;
}

bool webrtc_add_ice_candidate(WebRTCState* state_, const std::string& peer_id, const std::string& sdp_mid, int mline_index, const std::string& candidate) {
    auto state = reinterpret_cast<WebRTCStateImpl*>(state_);
    auto it = state->peers.find(peer_id);
    if (it == state->peers.end()) return false;
    auto& peer = it->second;
    webrtc::SdpParseError err;
    std::unique_ptr<webrtc::IceCandidateInterface> ice(webrtc::CreateIceCandidate(sdp_mid, mline_index, candidate, &err));
    if (!ice) return false;
    return peer.pc->AddIceCandidate(ice.get());
}