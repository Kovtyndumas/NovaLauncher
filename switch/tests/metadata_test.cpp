#include "../source/metadata.hpp"
#include <cassert>
#include <iostream>
using namespace nova;
static Json parse(const std::string& s) { return Parser(s).parse(); }
int main() {
    auto modern = version_from(parse(R"({"id":"1.21.1","javaVersion":{"majorVersion":21},"libraries":[{"name":"x"}]})"));
    assert(modern.id == "1.21.1" && modern.java_major == 21 && !modern.legacy_default);
    auto old = version_from(parse(R"({"id":"1.12.2"})"));
    assert(old.java_major == 8 && old.legacy_default);
    auto newer = version_from(parse(R"({"id":"26.3","javaVersion":{"majorVersion":25}})"));
    assert(newer.java_major == 25);
    std::vector<Runtime> rs = {
        runtime_from(parse(R"({"id":"desktop","abi":"linux-aarch64","majorVersion":21})")),
        runtime_from(parse(R"({"id":"switch21","abi":"switch-aarch64","majorVersion":21})"))
    };
    assert(select_runtime(rs, 21) && select_runtime(rs, 21)->id == "switch21");
    assert(!select_runtime(rs, 8) && !select_runtime(rs, 25));
    assert(parse(R"({"name":"\uD83D\uDE00"})").get("name")->value.size() == 4);
    for (auto bad : {"{", "[1,]", "{\"a\":1,\"a\":2}", "01", "true false", "\"\\uD800\""}) {
        bool failed = false;
        try { parse(bad); } catch (const std::exception&) { failed = true; }
        assert(failed);
    }
    bool failed = false;
    try { version_from(parse(R"({"id":"x","javaVersion":{"majorVersion":"21"}})")); }
    catch (const std::exception&) { failed = true; }
    assert(failed);
    std::cout << "metadata tests passed\n";
}
