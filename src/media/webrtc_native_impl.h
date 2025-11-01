#ifndef WEBRTC_NATIVE_IMPL_H
#define WEBRTC_NATIVE_IMPL_H

#include <string>
#include <vector>

struct RtcIceServer {
    std::vector<std::string> urls;
    std::string username;
    std::string credential;
};

struct RtcConfig {
    std::vector<RtcIceServer> servers;
};

struct WebRTCState; // opaque handle

// SDP and ICE callbacks (opaque to Qt)
using SdpCallback = void(*)(const char* peer_id, const char* type, const char* sdp, void* user);
using IceCallback = void(*)(const char* peer_id, const char* sdp_mid, int mline_index, const char* candidate, void* user);
using TrackCallback = void(*)(const char* peer_id, const char* kind, void* user);

// Lifecycle
WebRTCState* webrtc_init(const RtcConfig& cfg);
void webrtc_shutdown(WebRTCState* state);

// Callbacks
void webrtc_set_callbacks(WebRTCState* state,
                          SdpCallback offer_cb,
                          SdpCallback answer_cb,
                          IceCallback ice_cb,
                          TrackCallback track_added_cb,
                          TrackCallback track_removed_cb,
                          void* user);

// Peer operations
bool webrtc_create_peer(WebRTCState* state, const std::string& peer_id);
bool webrtc_add_local_audio(WebRTCState* state, const std::string& peer_id);
bool webrtc_create_offer(WebRTCState* state, const std::string& peer_id);
bool webrtc_set_remote_offer(WebRTCState* state, const std::string& peer_id, const std::string& type, const std::string& sdp);
bool webrtc_create_answer(WebRTCState* state, const std::string& peer_id);
bool webrtc_set_remote_answer(WebRTCState* state, const std::string& peer_id, const std::string& type, const std::string& sdp);
bool webrtc_add_ice_candidate(WebRTCState* state, const std::string& peer_id, const std::string& sdp_mid, int mline_index, const std::string& candidate);

#endif // WEBRTC_NATIVE_IMPL_H