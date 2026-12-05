#ifdef __ANDROID__
#include <jni.h>
#include <SDL.h>
#include <mutex>
#include <vector>
#include <string>

static std::mutex g_mtx;
static std::vector<std::string> g_pending;

extern "C" JNIEXPORT void JNICALL
Java_org_libsdl_app_ImagePicker_onFiles(JNIEnv* env, jclass, jobjectArray arr) {
    int n = env->GetArrayLength(arr);
    std::vector<std::string> v;
    for (int i = 0; i < n; ++i) {
        jstring s = (jstring)env->GetObjectArrayElement(arr, i);
        const char* c = env->GetStringUTFChars(s, nullptr);
        if (c) { v.push_back(std::string(c)); env->ReleaseStringUTFChars(s, c); }
        env->DeleteLocalRef(s);
    }
    std::lock_guard<std::mutex> lk(g_mtx);
    g_pending = v;
}

std::vector<std::string> AndroidPickImages() {
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        g_pending.clear();
    }
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    if (!env) return std::vector<std::string>();
    jclass cls = env->FindClass("org/libsdl/app/ImagePicker");
    if (!cls) return std::vector<std::string>();
    jmethodID mid = env->GetStaticMethodID(cls, "pick", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    env->DeleteLocalRef(cls);

    for (int i = 0; i < 1800; ++i) {
        SDL_Delay(100);
        std::lock_guard<std::mutex> lk(g_mtx);
        if (!g_pending.empty()) return g_pending;
    }
    return std::vector<std::string>();
}
#endif
