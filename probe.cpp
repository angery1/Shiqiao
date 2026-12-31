#include "scan.h"
#include <cstdio>
int wmain(int argc, wchar_t **argv) {
    bool detailed = argc > 1 && S(argv[1]) == L"--details";
    bool locations = argc > 1 && S(argv[1]) == L"--locations";
    int arg = detailed || locations ? 2 : 1;
    bool find = argc > arg + 1 && S(argv[arg]) == L"--find";
    Settings c;
    c.load();
    Library db;
    ULONGLONG start = GetTickCount64();
    db.scan(c);
    fprintf(stderr, "%zu rows | %d warnings | %d dirs | %llu ms\n", db.all.size(), db.errors, db.walks,
            GetTickCount64() - start);
    SkillSearch lookup(db.all, c, find ? argv[arg + 1] : L"");
    std::vector<int> indices;
    for (int i = 0; i < (int)db.all.size(); ++i)
        if (lookup.include(i))
            indices.push_back(i);
    if (find)
        lookup.sort(indices);
    for (int i : indices) {
        auto &s = db.all[i];
        if (locations) {
            for (int j = 0; j < s.locations(); ++j) {
                const auto &src = s.source(j);
                auto row = utf8(num(s.app) + L"\t" + num(src.kind) + L"\t" + s.id + L"\t" + s.title + L"\t" +
                                s.cmd() + L"\t" + src.path + L"\t" + num(s.locations()) + L"\t" +
                                num(s.starred(c)) + L"\t" + s.note(c) + L"\t" + s.category(c) + L"\n");
                fwrite(row.data(), 1, row.size(), stdout);
            }
            continue;
        }
        std::string u = utf8(num(s.app) + L"\t" + num(s.kind) + L"\t" + s.id + L"\t" + s.title + L"\t" +
                             s.cmd() + L"\t" + s.path + L"\t" + s.desc +
                             (detailed ? L"\t" + s.summary + L"\t" + s.category(c) + L"\t" +
                                             (s.customized(c) ? L"manual"
                                              : s.needsReview ? L"review"
                                              : s.generated() ? L"rules"
                                                              : L"existing")
                                       : L"") +
                             L"\n");
        fwrite(u.data(), 1, u.size(), stdout);
    }
    return 0;
}
