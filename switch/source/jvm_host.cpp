#include "jvm_host.hpp"
#include "utf8.hpp"
#include <jni.h>
#include <algorithm>
#include <limits>

namespace nova {
int run_java(const JvmRequest& request, std::string& error) {
    error.clear();
    if (request.main_class.empty() || request.main_class.find('\0') != std::string::npos ||
        request.options.size() > static_cast<size_t>(std::numeric_limits<jint>::max()) ||
        request.arguments.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        error = "Invalid JVM request";
        return 1;
    }
    std::vector<std::vector<uint16_t>> args;
    try {
        for (const auto& arg : request.arguments) {
            args.push_back(utf16(arg));
            if (args.back().size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
                error = "Java argument too long"; return 1;
            }
        }
    } catch (const std::exception& e) { error = e.what(); return 1; }
    std::vector<std::string> option_text = request.options;
    std::vector<JavaVMOption> options;
    for (auto& text : option_text) {
        if (text.find('\0') != std::string::npos) { error = "Invalid JVM option"; return 1; }
        options.push_back({text.data(), nullptr});
    }
    JavaVMInitArgs init{};
    init.version = JNI_VERSION_1_8;
    init.nOptions = static_cast<jint>(options.size());
    init.options = options.data();
    init.ignoreUnrecognized = JNI_FALSE;
    JavaVM* vm = nullptr;
    JNIEnv* env = nullptr;
    jint status = JNI_CreateJavaVM(&vm, reinterpret_cast<void**>(&env), &init);
    if (status != JNI_OK || !env || !vm) { error = "JNI_CreateJavaVM failed: " + std::to_string(status); return 2; }
    auto failed = [&]() {
        if (!env->ExceptionCheck()) return false;
        env->ExceptionDescribe();
        env->ExceptionClear();
        error = "Java exception; see JVM output";
        return true;
    };
    std::string cls = request.main_class;
    std::replace(cls.begin(), cls.end(), '.', '/');
    jclass main_class = env->FindClass(cls.c_str());
    bool bad = failed() || !main_class;
    jmethodID main_method = nullptr;
    if (!bad) { main_method = env->GetStaticMethodID(main_class, "main", "([Ljava/lang/String;)V"); bad = failed() || !main_method; }
    jclass string_class = nullptr;
    if (!bad) { string_class = env->FindClass("java/lang/String"); bad = failed() || !string_class; }
    jobjectArray array = nullptr;
    if (!bad) {
        array = env->NewObjectArray(static_cast<jsize>(args.size()), string_class, nullptr);
        bad = failed() || !array;
    }
    for (size_t i = 0; !bad && i < args.size(); ++i) {
        // NewString accepts UTF-16, including supplementary Unicode characters.
        static const jchar empty = 0;
        auto ptr = args[i].empty() ? &empty : reinterpret_cast<const jchar*>(args[i].data());
        jstring value = env->NewString(ptr, static_cast<jsize>(args[i].size()));
        bad = failed() || !value;
        if (!bad) {
            env->SetObjectArrayElement(array, static_cast<jsize>(i), value);
            bad = failed();
        }
        if (value) env->DeleteLocalRef(value);
    }
    if (!bad) { env->CallStaticVoidMethod(main_class, main_method, array); bad = failed(); }
    if (array) env->DeleteLocalRef(array);
    if (string_class) env->DeleteLocalRef(string_class);
    if (main_class) env->DeleteLocalRef(main_class);
    status = vm->DestroyJavaVM();
    if (status != JNI_OK && !bad) { error = "DestroyJavaVM failed"; return 3; }
    if (bad) { if (error.empty()) error = "Java entry point unavailable"; return 4; }
    return 0;
}
}
