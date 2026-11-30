#pragma once
#include "staging.hpp"
#include "credentials.hpp"
namespace moobee {
bool nativeManifest(const std::string& body,const std::string& root,Stage& result);
bool initializeTransferReservations();
void shutdownTransferReservations();
enum class Step {Failed,Progress,Verified,Retryable,Paused,Contended};
Step nativeDownloadStep(const Credentials& creds,const std::string& id,const std::string& root,uint64_t& bytes,CancelCheck cancel=nullptr,void* context=nullptr,uint64_t* payloadBytes=nullptr);
}
