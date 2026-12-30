#include "scan.h"
#include <cstdio>
int main() {
    Settings c;
    c.load();
    Library db;
    ULONGLONG start = GetTickCount64();
    db.scan(c);
    fprintf(stderr, "%zu rows | %d warnings | %d dirs | %llu ms\n", db.all.size(), db.errors, db.walks,
            GetTickCount64() - start);
    for (auto &s : db.all) {
        std::string u = utf8(num(s.app) + L"\t" + num(s.kind) + L"\t" + s.id + L"\t" + s.title + L"\t" +
                             s.cmd() + L"\t" + s.path + L"\t" + s.desc + L"\n");
        fwrite(u.data(), 1, u.size(), stdout);
    }
}
