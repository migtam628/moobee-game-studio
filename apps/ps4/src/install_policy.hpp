#pragma once
#include "staging.hpp"
namespace moobee {
enum class InstallEligibility {Unsupported,Unverified,ConfirmationRequired,ManualReady};
// No automatic installation adapter is enabled. A verified file and local
// confirmation permit manual handoff only; never bypass platform licensing.
inline InstallEligibility installationEligibility(const Stage& stage,bool manualSupported,bool confirmed,CancelCheck cancel=nullptr,void* context=nullptr){if(!manualSupported)return InstallEligibility::Unsupported;if(!verifiedStage(stage,cancel,context))return InstallEligibility::Unverified;return confirmed?InstallEligibility::ManualReady:InstallEligibility::ConfirmationRequired;}
}
