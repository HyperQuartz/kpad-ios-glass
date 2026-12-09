// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <jni.h>
#include <cstdint>

namespace hyperapple {

enum class InstallResult { Skipped, Installed, Retained };

struct GlassHookBackend {
    int (*hook)(void* target, void* replacement, void** original);
    int (*unhook)(void* target);
};

InstallResult installGlassMaterial(GlassHookBackend backend = {}, JavaVM* vm = nullptr,
                                   bool systemUi = false, bool discoverWindows = false);
bool glassEnabled();
bool glassDiagnosticsEnabled();
bool windowBackdropDiscoverySupported();
void registerWindowBackdrop(std::uint64_t nodeId);
void unregisterWindowBackdrop(std::uint64_t nodeId);

} // namespace hyperapple
