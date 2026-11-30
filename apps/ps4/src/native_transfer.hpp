#pragma once
#include "staging.hpp"
#include "credentials.hpp"
namespace moobee {
bool nativeManifest(const std::string& body,const std::string& root,Stage& result);
bool initializeTransferReservations();
void shutdownTransferReservations();
// Unknown local bytes: network failed before the local file could be inspected.
constexpr uint64_t UnknownLocalBytes=UINT64_MAX;
inline uint64_t knownLocalBytes(uint64_t observed,uint64_t previous){return observed==UnknownLocalBytes?previous:observed;}
inline bool retryableReply(const Reply& r){return r.status==408||r.status==429||r.status==502||r.status==503||r.status==504||((r.status==0||r.status==200||r.status==201)&&std::string(r.stage)=="request-deadline");}
enum class Step {Failed,Progress,Verified,Retryable,Paused,Contended};
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel=nullptr,void* context=nullptr,uint64_t* payloadBytes=nullptr);
}
