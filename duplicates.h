#pragma once
#include "library.h"

// Only inspect local, active, same-command candidates. Keep entries separate if a
// comparison cannot finish safely, including on cloud placeholders or links.
namespace Copies {
using Tree = std::map<S, DWORD>;
struct Budget {
    int entries = 4096, pairs = 256;
    U64 bytes = 32 * 1024 * 1024;
};
inline bool contents(const S &root, const S &prefix, Tree &tree, Budget &left, int depth = 0) {
    if (depth > 8 || left.entries <= 0)
        return false;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileExW((root + prefix + L"*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch,
                                nullptr, 0);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    bool ok = true;
    do {
        S name = f.cFileName;
        if (name == L"." || name == L"..")
            continue;
        if (--left.entries < 0 ||
            (f.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE))) {
            ok = false;
            break;
        }
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (name == L".git" || name == L"__pycache__" || name == L".pytest_cache")
                continue;
            if (!contents(root, prefix + name + L"\\", tree, left, depth + 1)) {
                ok = false;
                break;
            }
        } else {
            if (f.nFileSizeHigh || f.nFileSizeLow > left.bytes || tree.size() >= 256) {
                ok = false;
                break;
            }
            tree.emplace(prefix + name, f.nFileSizeLow);
        }
    } while (FindNextFileW(h, &f));
    ok = ok && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(h);
    return ok;
}
inline bool sameFile(const S &a, const S &b, DWORD size) {
    auto open = [](const S &file) {
        return CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    };
    HANDLE first = open(a), second = open(b);
    LARGE_INTEGER n{}, m{};
    bool ok = first != INVALID_HANDLE_VALUE && second != INVALID_HANDLE_VALUE && GetFileSizeEx(first, &n) &&
              GetFileSizeEx(second, &m) && n.QuadPart == size && m.QuadPart == size;
    char x[8192], y[8192];
    while (ok && size) {
        DWORD chunk = std::min<DWORD>(sizeof x, size), nx = 0, ny = 0;
        ok = ReadFile(first, x, chunk, &nx, nullptr) && nx == chunk &&
             ReadFile(second, y, chunk, &ny, nullptr) && ny == chunk && !memcmp(x, y, chunk);
        size -= chunk;
    }
    if (first != INVALID_HANDLE_VALUE)
        CloseHandle(first);
    if (second != INVALID_HANDLE_VALUE)
        CloseHandle(second);
    return ok;
}
inline bool identical(const Skill &s, const Skill &t, Budget &left) {
    if (left.entries <= 0 || left.pairs <= 0)
        return false;
    --left.pairs;
    if (s.stamp == 0 || t.stamp == 0 || s.desc != t.desc || s.sourceTitle != t.sourceTitle ||
        s.sourceBrief != t.sourceBrief || s.cmd() != t.cmd())
        return false;
    S a = parent(s.path) + L"\\", b = parent(t.path) + L"\\";
    Tree x, y;
    if (!contents(a, L"", x, left) || !contents(b, L"", y, left) || x.empty() || x != y)
        return false;
    for (const auto &file : x) {
        U64 cost = 2ULL * file.second;
        if (cost > left.bytes)
            return false;
        left.bytes -= cost;
        if (!sameFile(a + file.first, b + file.first, file.second))
            return false;
    }
    return true;
}
inline void merge(std::vector<Skill> &rows) {
    Budget left;
    std::map<std::pair<int, S>, std::vector<size_t>> candidates;
    // The scanner visits personal installations before projects. Keep that order
    // for the default location, including when an identical copy is added later.
    size_t out = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        auto &s = rows[i];
        if (left.entries > 0 && left.pairs > 0 && s.kind <= Project && s.plugin.empty() && !s.id.empty()) {
            auto &group = candidates[{s.app, s.id}];
            auto found = std::find_if(group.begin(), group.end(),
                                      [&](size_t j) { return identical(rows[j], s, left); });
            if (found != group.end()) {
                rows[*found].copies.emplace_back(std::move(static_cast<SkillSource &>(s)));
                continue;
            }
            group.push_back(out);
        }
        if (out != i)
            rows[out] = std::move(s);
        ++out;
    }
    rows.resize(out);
}
} // namespace Copies
