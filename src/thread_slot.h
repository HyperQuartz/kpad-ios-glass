// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <pthread.h>

namespace hyperapple {

// Per-thread storage using POSIX pthread_key_create instead of C++ thread_local
// destructors, avoiding __cxa_thread_atexit / linker64 soinfo lookups when
// loaded from an unlinked memfd by NyaZygisk.
template <typename T, int Tag = 0>
class ThreadSlot {
public:
    static T& get() {
        pthread_once(&once_, &initKey);
        auto* value = static_cast<T*>(pthread_getspecific(key_));
        if (!value) {
            value = new T();
            pthread_setspecific(key_, value);
        }
        return *value;
    }

private:
    static void initKey() {
        pthread_key_create(&key_, &destroy);
    }

    static void destroy(void* ptr) {
        delete static_cast<T*>(ptr);
    }

    static inline pthread_once_t once_ = PTHREAD_ONCE_INIT;
    static inline pthread_key_t key_{};
};

} // namespace hyperapple
