#include "scan.h"
#include <cstdio>
int main(int argc, char **argv) {
    bool detailed = argc > 1 && std::string(argv[1]) == "--details";
    Settings c;
    c.load();
    Library db;
    ULONGLONG start = GetTickCount64();
    db.scan(c);
    fprintf(stderr, "%zu rows | %d warnings | %d dirs | %llu ms\n", db.all.size(), db.errors, db.walks,
            GetTickCount64() - start);
    for (auto &s : db.all) {
        std::string u = utf8(num(s.app) + L"\t" + num(s.kind) + L"\t" + s.id + L"\t" + s.title + L"\t" +
                             s.cmd() + L"\t" + s.path + L"\t" + s.desc +
                             (detailed ? L"\t" + s.summary + L"\t" + s.category(c) + L"\t" +
                                             (s.refined       ? L"local-ai"
                                              : s.canImprove  ? L"pending"
                                              : s.generated() ? L"rules"
                                                              : L"existing")
                                       : L"") +
                             L"\n");
        fwrite(u.data(), 1, u.size(), stdout);
    }
}
