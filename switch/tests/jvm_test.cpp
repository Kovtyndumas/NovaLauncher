#include "../source/jvm_host.hpp"
#include "../source/utf8.hpp"
#include <cassert>
#include <iostream>

int main(int argc, char** argv) {
    assert(argc == 2);
    assert(nova::utf16("hello").size() == 5);
    assert(nova::utf16("\xF0\x9F\x98\x80").size() == 2);
    bool rejected = false;
    try { nova::utf16("\xC0\x80"); } catch (const std::exception&) { rejected = true; }
    assert(rejected);
    nova::JvmRequest request;
    request.options = {std::string("-Djava.class.path=") + argv[1]};
    request.main_class = "JavaSmoke";
    request.arguments = {"hello", "\xF0\x9F\x98\x80"};
    std::string error;
    int result = nova::run_java(request, error);
    if (result) std::cerr << error << "\n";
    return result;
}
