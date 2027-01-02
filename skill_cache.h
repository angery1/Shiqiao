#pragma once
#include "skill_install.h"

namespace SkillUpdates {
// TTL is per installation, not per machine. A newly discovered source gets
// checked even when other entries were checked earlier on the same day.
inline S cacheKey(const Entry &e) {
    WIN32_FILE_ATTRIBUTE_DATA stat{};
    if (!e.src.valid() || !GetFileAttributesExW(e.file.c_str(), GetFileExInfoStandard, &stat))
        return {};
    auto t = stat.ftLastWriteTime;
    return digest(e.baselineKey() + L"|" + e.version + L"|" + std::to_wstring(t.dwHighDateTime) + L"|" +
                  std::to_wstring(t.dwLowDateTime) + L"|" + std::to_wstring(stat.nFileSizeLow));
}
inline bool fresh(const Result &r, U64 now) {
    return r.checked && r.checked <= now && now - r.checked < (r.state == State::Failed ? 1800u : 86400u);
}
inline void loadChecks(Catalog &c, bool cached = true) {
    Dict rows = cached ? readPairs(parent(c.sourceFile) + L"\\skill-results.tsv") : Dict{};
    U64 now = clockSeconds();
    for (auto &e : c.rows) {
        if (!e.src.valid())
            continue;
        e.canRestore = direct(e) && !backupPath(e).empty();
        if (!cached)
            continue;
        auto hit = rows.find(cacheKey(e));
        if (hit == rows.end())
            continue;
        auto f = split(hit->second, L'|');
        if (f.size() < 10 || f[0].size() != 1 || f[0][0] < L'4' || f[0][0] > L'7' || f[1].size() > 16 ||
            f[1].find_first_not_of(L"0123456789") != S::npos ||
            (!f[5].empty() && (!validPath(f[5]) || leaf(f[5]) != (e.plugin ? L"plugin.json" : L"SKILL.md"))))
            continue;
        Result r;
        r.state = State(f[0][0] - L'0');
        r.checked = wcstoull(f[1].c_str(), nullptr, 10);
        if (!fresh(r, now))
            continue;
        r.remote = plainVersion(f[2]);
        r.scope = f[3];
        r.reason = f[4];
        r.resolvedPath = f[5];
        r.localFile = f[6];
        r.remoteFile = f[7];
        r.fileSet = f[8];
        for (size_t i = 10; i < f.size(); ++i)
            if (validPath(f[i]))
                r.differences.push_back(f[i]);
        e.result = std::move(r);
    }
}
inline bool saveChecks(Catalog &c) {
    Dict cache;
    for (auto &e : c.rows) {
        auto &r = e.result;
        if (!fresh(r, clockSeconds()) || r.state < State::Same)
            continue;
        S key = cacheKey(e);
        if (key.empty())
            continue;
        S text = num(int(r.state)) + L"|" + std::to_wstring(r.checked) + L"|" + r.remote + L"|" + r.scope +
                 L"|" + replace(flat(r.reason), L"|", L" ") + L"|" + r.resolvedPath + L"|" + r.localFile +
                 L"|" + r.remoteFile + L"|" + r.fileSet + L"|v1";
        for (auto &file : r.differences)
            if (validPath(file) && text.size() + file.size() < 2000)
                text += L"|" + file;
        cache[key] = text;
    }
    return writePairs(parent(c.sourceFile) + L"\\skill-results.tsv", cache);
}

constexpr UINT appliedMessage = WM_APP + 23;
struct Deployment {
    HWND window = nullptr;
    std::atomic<bool> cancel{false}, done{false};
    std::atomic<int> completed{0};
    bool rollback = false, unattended = false;
    std::vector<Entry> work;
    std::vector<Outcome> results;
    void run() {
        for (auto &e : work) {
            if (cancel)
                break;
            Client client(cancel);
            Installer<Client> installer(client);
            try {
                results.push_back(rollback ? installer.restore(e) : installer.apply(e, unattended));
            } catch (...) {
                results.push_back(Outcome::fail(L"无法完成操作，请重新检查。"));
            }
            ++completed;
            PostMessageW(window, appliedMessage, 0, 0);
        }
        done = true;
        PostMessageW(window, appliedMessage, 0, 0);
    }
    static DWORD WINAPI start(LPVOID data) {
        std::unique_ptr<std::shared_ptr<Deployment>> ref(static_cast<std::shared_ptr<Deployment> *>(data));
        (*ref)->run();
        return 0;
    }
    static bool launch(const std::shared_ptr<Deployment> &op) {
        if (!op || op->work.empty())
            return false;
        auto ptr = new std::shared_ptr<Deployment>(op);
        HANDLE thread = CreateThread(nullptr, 0, start, ptr, 0, nullptr);
        if (!thread) {
            delete ptr;
            return false;
        }
        CloseHandle(thread);
        return true;
    }
};
} // namespace SkillUpdates
