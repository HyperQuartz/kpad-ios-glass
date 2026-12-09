// SPDX-License-Identifier: Apache-2.0
#include "glass_config.h"
#include "glass_hooks.h"
#include "hyos_glass_material.h"
#include "window_backdrop.h"

#include <sys/types.h>

#include "zygisk.hpp"
#include "zygisk_next_api.h"

#include <android/log.h>
#include <string>
#include <string_view>

namespace {

constexpr char kLogTag[] = "KPadIosGlass";

std::string readJavaString(JNIEnv* env, jstring value) {
    if (!value) {
        return {};
    }
    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) {
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
        return {};
    }
    std::string result(chars);
    env->ReleaseStringUTFChars(value, chars);
    return result;
}

std::string appPackage(JNIEnv* env, const zygisk::AppSpecializeArgs& args) {
    auto package = readJavaString(env, args.app_data_dir);
    const auto separator = package.rfind('/');
    if (separator != std::string::npos && separator + 1 < package.size()) {
        package.erase(0, separator + 1);
        return package;
    }
    package = readJavaString(env, args.nice_name);
    if (const auto colon = package.find(':'); colon != std::string::npos) {
        package.resize(colon);
    }
    return package;
}

bool isMainProcessName(JNIEnv* env, jstring niceName, std::string_view package) {
    if (!niceName) {
        return true;
    }
    const auto name = readJavaString(env, niceName);
    return name.empty() || name == package;
}

class AppleGlassModule final : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api* api, JNIEnv* env) override {
        api_ = api;
        env_ = env;
        env->GetJavaVM(&vm_);
    }

    void preAppSpecialize(zygisk::AppSpecializeArgs* args) override {
        if (args->is_child_zygote && *args->is_child_zygote) {
            api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        const auto package = appPackage(env_, *args);
        if (!hyperapple::isHwuiTargetPackage(package) ||
            !isMainProcessName(env_, args->nice_name, package) ||
            !hyperapple::glassEnabled()) {
            api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        const auto result = hyperapple::installGlassMaterial(
            {}, vm_, package == "com.android.systemui", false);
        if (result == hyperapple::InstallResult::Skipped) {
            api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        if (result == hyperapple::InstallResult::Installed &&
            hyperapple::glassDiagnosticsEnabled()) {
            __android_log_print(ANDROID_LOG_DEBUG, kLogTag,
                                "Installed HWUI iOS Glass in %s (clarity=%.1f)",
                                package.c_str(), static_cast<double>(hyperapple::kFixedClarity));
        }
    }

    void preServerSpecialize(zygisk::ServerSpecializeArgs*) override {
        api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
    }

private:
    zygisk::Api* api_ = nullptr;
    JNIEnv* env_ = nullptr;
    JavaVM* vm_ = nullptr;
};

hyperapple::GlassHookBackend hyosBackend;
hyperapple::HyosPltHook hyosPltHook;

void onHyosAppSpecialized(const ZnHyosAppSpecializeArgs* args) {
    if (!args || !args->package_name) {
        return;
    }
    const std::string_view package(args->package_name);
    if (!hyperapple::isHyosTargetPackage(package) || !hyperapple::glassEnabled()) {
        return;
    }
    // Launcher/Dock renders exclusively through libhyper_os_flutter.so (Impeller/Vulkan);
    // skip HWUI scanning/hooking here to eliminate 17MB ELF scan overhead.
    hyperapple::installHyosGlassMaterial(hyosBackend, hyosPltHook);
    if (hyperapple::glassDiagnosticsEnabled()) {
        const char* process = args->process_name ? args->process_name : package.data();
        __android_log_print(ANDROID_LOG_DEBUG, kLogTag,
                            "Installed HyOS iOS Glass in %s (clarity=%.1f)",
                            process, static_cast<double>(hyperapple::kFixedClarity));
    }
}

void onZnLoaded(void*, const ZygiskNextAPI* api) {
    if (!api || !api->getRuntime || !api->inlineHook || !api->inlineUnhook) {
        return;
    }
    const auto* runtime = api->getRuntime();
    if (!runtime || runtime->type != ZN_RUNTIME_HYOS ||
        runtime->api_version < ZYGISK_NEXT_HYOS_API_VERSION || !runtime->registerModule) {
        return;
    }
    hyosBackend = {api->inlineHook, api->inlineUnhook};
    hyosPltHook = api->pltHook;
    static constexpr ZygiskNextHyosModule module{ZYGISK_NEXT_HYOS_API_VERSION, onHyosAppSpecialized};
    if (runtime->registerModule(&module) != ZN_SUCCESS) {
        __android_log_write(ANDROID_LOG_WARN, kLogTag, "HyOS child callback registration failed");
    } else if (hyperapple::glassDiagnosticsEnabled()) {
        __android_log_print(ANDROID_LOG_DEBUG, kLogTag, "Registered HyOS child callback (API %d)",
                            runtime->api_version);
    }
}

} // namespace

REGISTER_ZYGISK_MODULE(AppleGlassModule)

extern "C" {
ZygiskNextModule zn_module{ZYGISK_NEXT_API_VERSION, onZnLoaded};
}
