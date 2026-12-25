#pragma once
#include <string>
#include <vector>

namespace nova {
struct JvmRequest {
    std::vector<std::string> options;
    std::string main_class;
    std::vector<std::string> arguments;
};

// Runs one JVM in the calling process. The caller must keep the VM host and
// its native libraries alive until this function returns.
int run_java(const JvmRequest& request, std::string& error);
}
