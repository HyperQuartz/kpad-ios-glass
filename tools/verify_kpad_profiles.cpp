// SPDX-License-Identifier: Apache-2.0
#include "../src/demo_hwui_profile.h"
#include "../src/hyos_glass_profile.h"

#include <chrono>
#include <cstdio>
#include <dlfcn.h>
#include <link.h>
#include <string_view>

namespace {

int findFlutter(dl_phdr_info* info, std::size_t, void* opaque) {
    if (!info->dlpi_name) {
        return 0;
    }
    const std::string_view name(info->dlpi_name);
    if (name != "libhyper_os_flutter.so" && !name.ends_with("/libhyper_os_flutter.so")) {
        return 0;
    }
    *static_cast<hyperapple::HyosGlassProfile*>(opaque) =
        hyperapple::resolveHyosGlassProfile(*info);
    return 1;
}

} // namespace

int main() {
    void* hwuiHandle = dlopen("/system/lib64/libhwui.so", RTLD_LAZY);
    if (!hwuiHandle) {
        std::printf("HWUI dlopen failed: %s\n", dlerror());
        return 1;
    }
    const auto t0 = std::chrono::steady_clock::now();
    const auto hwui = hyperapple::resolveDemoHwuiProfile();
    const auto hwuiMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t0).count();
    std::printf("HWUI resolveDemoHwuiProfile: ok=%d shadeBlur=%d nameOff=%zu nodeId=%d recCtxOff=%zu (%.2f ms)\n",
                static_cast<bool>(hwui),
                hwui.shade.setBackgroundBlurRadius != nullptr,
                hwui.shade.renderNodeNameOffset,
                hwui.shade.renderNodeId != nullptr,
                hwui.recordingContextOffset,
                hwuiMs);

    void* flutterHandle = dlopen("/system_ext/lib64/libhyper_os_flutter.so", RTLD_LAZY);
    if (!flutterHandle) {
        std::printf("HyOS dlopen failed: %s\n", dlerror());
        return 1;
    }
    hyperapple::HyosGlassProfile hyos;
    const auto t1 = std::chrono::steady_clock::now();
    dl_iterate_phdr(findFlutter, &hyos);
    const auto hyosMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t1).count();
    std::printf("HyOS resolveHyosGlassProfile: ok=%d render=%p density=%p extArgs=%d (%.2f ms)\n",
                static_cast<bool>(hyos),
                hyos.at(hyperapple::HyosSite::Render),
                hyos.density,
                hyos.hasExtendedBackdropArguments(),
                hyosMs);

    dlclose(flutterHandle);
    dlclose(hwuiHandle);
    return (hwui && hyos) ? 0 : 2;
}
