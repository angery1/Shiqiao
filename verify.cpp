// Verification uses the installed public key. It never signs anything.
#include "update.h"
#include <cassert>
#include <cstdio>
static std::string load(const char *filename) {
    auto f = fopen(filename, "rb");
    if (!f)
        return {};
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    std::string out(n, 0);
    size_t size = fread(&out[0], 1, n, f);
    fclose(f);
    out.resize(size);
    return out;
}
int main() {
    using namespace Updates;
    auto m = load("Shiqiao.update");
    auto exe = load("Shiqiao.exe");
    Release good, bad;
    assert(good.parse(m));
    assert(good.ver == SHIQIAO_VERSION);
    good.body = exe;
    assert(good.matches());
    assert(!install(good));
    auto mismatch = good;
    mismatch.ver = "9999.0.1";
    assert(!install(mismatch));
    assert(version("1.10.0") > version("1.9.99"));
    assert(version("1.0.0") > version("0.99.99"));
    for (auto s : {"", "1", "0.1", "../2.0.1", "5.x.3", "01.01.0.", "1.0.3.4", "1.0.-1", "1..1"})
        assert(version(s) < 0);
    for (size_t i : {size_t(0), size_t(9), size_t(17), size_t(81), m.size() - 10}) {
        auto broken = m;
        broken[i] ^= 1;
        assert(!bad.parse(broken));
    }
    assert(!bad.parse(m + "x"));
    assert(!bad.parse(m.substr(0, m.size() - 1)));
    good.body.back() ^= 1;
    assert(!good.matches());
    good.body = exe.substr(0, exe.size() - 1);
    assert(!good.matches());
    printf("Signed manifest, version checks, size, tampering and downgrade guard passed.\n");
}
