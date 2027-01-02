#pragma once
#include "scan.h"
#include "update.h"

// Source discovery is deliberately separate from Library::scan. It runs only
// when the user opens the skill update page, and never performs a network call.
namespace SkillUpdates {
enum class State { Unknown, Managed, Ready, Checking, Same, Newer, Review, Failed };
inline bool comparable(State s) {
    return s != State::Unknown && s != State::Managed;
}
inline bool safeSegment(const S &s, bool file = false) {
    if (s.empty() || s.size() > 180 || s == L"." || s == L".." || s.back() == L'.' || s.back() == L' ')
        return false;
    for (auto ch : s)
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
              ch == L'-' || ch == L'_' || ch == L'.' ||
              (file && (ch == L' ' || ch == L'+' || ch == L'@' || ch >= 0xa0))))
            return false;
    return true;
}
inline bool validPath(const S &s) {
    if (s.empty() || s.size() > 700)
        return false;
    for (auto &part : split(s, L'/'))
        if (!safeSegment(part, true))
            return false;
    return true;
}
inline bool objectId(const S &s, size_t len = 40) {
    return s.size() == len && s.find_first_not_of(L"0123456789abcdefABCDEF") == S::npos;
}
inline S encodePath(const S &s) {
    S out;
    static constexpr wchar_t digits[] = L"0123456789ABCDEF";
    for (unsigned char ch : utf8(s)) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' ||
            ch == '.' || ch == '_' || ch == '/')
            out += wchar_t(ch);
        else {
            out += L'%';
            out += digits[ch >> 4];
            out += digits[ch & 15];
        }
    }
    return out;
}
inline S decodePath(const S &s) {
    auto raw = utf8(s);
    std::string b;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] != '%') {
            b += raw[i];
            continue;
        }
        if (i + 2 >= raw.size())
            return {};
        S h = lc(wide(raw.substr(i + 1, 2)));
        if (!objectId(h, 2))
            return {};
        char c = (char)wcstoul(h.c_str(), nullptr, 16);
        if (!c || c == '/' || c == '\\')
            return {};
        b += c;
        i += 2;
    }
    S v = wide(b);
    return utf8(v) == b ? v : S();
}
struct Origin {
    S repo, ref = L"HEAD", path, evidence;
    S installedTree, installedFile, installedVersion, installedCommit;
    bool fixed = false, manual = false, package = false;
    bool valid() const {
        auto parts = split(repo, L'/');
        return parts.size() == 2 && safeSegment(parts.front()) && safeSegment(parts.back()) &&
               safeSegment(ref) &&
               (path.empty() || (validPath(path) && leaf(path) == (package ? L"plugin.json" : L"SKILL.md")));
    }
    S link() const {
        if (!valid())
            return {};
        S root = L"https://github.com/" + repo;
        if (path.empty())
            return ref == L"HEAD" ? root : root + L"/tree/" + ref;
        return root + L"/blob/" + ref + L"/" + encodePath(path);
    }
};
// Accept a GitHub repository, a folder URL or the exact SKILL.md. Never accept
// a host, query string, credentials, custom port or arbitrary raw download URL.
inline Origin parseLink(S text, bool shortForm = false, bool plugin = false) {
    Origin r;
    r.package = plugin;
    text = trim(text);
    if (text.size() > 1024 || text.find_first_of(L"?#\\\r\n\t") != S::npos)
        return {};
    if (starts(lc(text), L"https://github.com/"))
        text = text.substr(19);
    else if (!shortForm)
        return {};
    if (ends(text, L"/"))
        text.pop_back();
    auto parts = split(text, L'/');
    if (parts.size() < 2)
        return {};
    if (ends(parts[1], L".git"))
        parts[1].resize(parts[1].size() - 4);
    r.repo = parts[0] + L"/" + parts[1];
    if (parts.size() > 2) {
        if (parts.size() < 4 || (parts[2] != L"tree" && parts[2] != L"blob"))
            return {};
        r.ref = parts[3];
        r.fixed = objectId(r.ref);
        for (size_t i = 4; i < parts.size(); ++i) {
            auto part = decodePath(parts[i]);
            if (!safeSegment(part, true))
                return {};
            r.path += (i == 4 ? L"" : L"/") + part;
        }
        S entry = plugin ? L"plugin.json" : L"SKILL.md";
        if (parts[2] == L"blob" && leaf(r.path) != entry)
            return {};
        if (parts[2] == L"tree")
            r.path = r.path.empty() ? entry : r.path + L"/" + entry;
    }
    return r.valid() ? r : Origin{};
}
inline S plainVersion(S s) {
    s = trim(s);
    if (!s.empty() && (s[0] == L'v' || s[0] == L'V'))
        s.erase(0, 1);
    if (s.size() > 44 ||
        s.find_first_not_of(L"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-+") != S::npos)
        return {};
    return s;
}
// Compare complete numeric components. Do not order snapshots, build labels
// or pre-releases by lexical comparison.
inline int compareVersions(const S &a, const S &b) {
    auto x = split(plainVersion(a), L'.'), y = split(plainVersion(b), L'.');
    auto stable = [](const V &v) {
        if (v.size() < 2 || v.size() > 4)
            return false;
        for (auto &n : v)
            if (n.empty() || n.size() > 8 || n.find_first_not_of(L"0123456789") != S::npos)
                return false;
        return true;
    };
    if (!stable(x) || !stable(y))
        return 2;
    for (size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
        int n = i < x.size() ? _wtoi(x[i].c_str()) : 0, m = i < y.size() ? _wtoi(y[i].c_str()) : 0;
        if (n != m)
            return n > m ? 1 : -1;
    }
    return 0;
}
struct Head {
    S name, version, link;
};
inline Head header(const S &text) {
    Head h;
    auto lines = split(text.substr(0, 65536), L'\n');
    if (lines.empty() || trim(lines.front()) != L"---")
        return h;
    bool meta = false;
    for (size_t n = 1; n < lines.size() && n <= 300; ++n) {
        const S &row = lines[n];
        S line = trim(row);
        if (line == L"---" || line == L"...")
            return h;
        if (line.empty() || line[0] == L'#')
            continue;
        auto sep = line.find(L':');
        bool top = row.find_first_not_of(L" \t") == 0;
        if (top)
            meta = line == L"metadata:";
        if (sep == S::npos || (!top && !meta))
            continue;
        auto k = trim(line.substr(0, sep)), v = scalar(line.substr(sep + 1));
        if (top && k == L"name")
            h.name = v;
        if (k == L"version" && (top || h.version.empty()))
            h.version = plainVersion(v);
        if ((k == L"repository" || k == L"official_repository" || k == L"source" ||
             (k == L"homepage" && h.link.empty())) &&
            parseLink(v).valid())
            h.link = v;
    }
    return {}; // unfinished front matter
}
inline bool regularFile(const S &path) {
    auto a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES &&
           !(a & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_REPARSE_POINT));
}
inline bool locationOK(const S &p) {
    return !p.empty() && localPath(p) && GetDriveTypeW(p.substr(0, 3).c_str()) == DRIVE_FIXED;
}
inline S digest(const S &s) {
    return wide(Updates::hex(Updates::sha256(utf8(s))));
}
inline Dict readPairs(const S &path) {
    Dict out;
    for (auto &line : split(readText(path, 2097152), L'\n')) {
        size_t pos = line.find(L'\t');
        if (pos && pos != S::npos && pos <= 1024 && line.size() <= 2200)
            out[line.substr(0, pos)] = trim(line.substr(pos + 1));
    }
    return out;
}
inline bool writePairs(const S &path, const Dict &items) {
    S body;
    for (auto &it : items)
        body += it.first + L"\t" + it.second + L"\n";
    if (!locationOK(path) || utf8(body).size() > 2097152)
        return false;
    CreateDirectoryW(parent(path).c_str(), nullptr);
    S temp = path + L"." + num((int)GetCurrentProcessId()) + L".tmp";
    if (!writeText(temp, body))
        return false;
    if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(temp.c_str());
    return false;
}
struct Result {
    State state = State::Ready;
    S remote, scope, reason, matchedFile, matchedTree, resolvedPath;
    V differences;
    S localFile, remoteFile, fileSet;
    Dict verified;
    U64 checked = 0;
};
struct Entry {
    int app = 0, quantity = 1;
    bool plugin = false, builtin = false, project = false, multiple = false, loosePlugin = false;
    bool trusted = false, canRestore = false;
    S dataDir, managedCommand;
    S id, title, file, key, version;
    V keys;
    Origin src;
    Result result;
    S binding; // hash of the physical location, never sent in a network request
    S baseFile, baseTree;
    S baselineKey() const { return digest(binding + L"|" + lc(src.repo) + L"|" + src.ref + L"|" + src.path); }
    S ledger() const { return dataDir + L"\\verified-" + baselineKey() + L".tsv"; }
    S link() const {
        auto origin = src;
        if (!result.resolvedPath.empty())
            origin.path = result.resolvedPath;
        return origin.link();
    }
};
inline Origin fromLock(const Json &lock, const S &id, const S &leafName) {
    auto &skills = lock.get(L"skills").obj;
    auto found = skills.find(id);
    if (found == skills.end())
        found = skills.find(leafName);
    if (found == skills.end())
        return {};
    const Json &value = found->second;
    S type = value.get(L"sourceType").val;
    if (!type.empty() && type != L"github")
        return {};
    Origin r = parseLink(value.get(L"source").val, true);
    if (!r.valid())
        r = parseLink(value.get(L"sourceUrl").val);
    S path = value.get(L"skillPath").val, ref = value.get(L"ref").val;
    while (starts(path, L"./"))
        path.erase(0, 2);
    if (!path.empty() && path != L"null")
        r.path = path;
    if (!ref.empty() && ref != L"null")
        r.ref = ref;
    if (objectId(value.get(L"skillFolderHash").val))
        r.installedTree = lc(value.get(L"skillFolderHash").val);
    r.evidence = L"安装锁文件";
    r.fixed = objectId(r.ref);
    return r.valid() ? r : Origin{};
}
inline Origin localGit(const S &dir) {
    auto path = dir + L"\\.git\\config";
    if (!regularFile(path) || (GetFileAttributesW((dir + L"\\.git").c_str()) & FILE_ATTRIBUTE_REPARSE_POINT))
        return {};
    bool origin = false;
    for (auto line : split(readText(path, 32768), L'\n')) {
        line = trim(line);
        if (starts(line, L"[")) {
            origin = lc(line) == L"[remote \"origin\"]";
            continue;
        }
        auto eq = line.find(L'=');
        if (!origin || eq == S::npos || lc(trim(line.substr(0, eq))) != L"url")
            continue;
        S url = trim(line.substr(eq + 1));
        if (starts(url, L"git@github.com:"))
            url = L"https://github.com/" + url.substr(15);
        auto r = parseLink(url);
        if (r.valid()) {
            r.path = L"SKILL.md";
            r.evidence = L"技能目录的 Git 来源";
            return r;
        }
    }
    return {};
}
inline std::map<S, Origin> receiptIndex(const S &codex) {
    std::map<S, Origin> out;
    S base = codex + L"\\skill-install-receipts\\";
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileW((base + L"*.json").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    Dict last;
    int budget = 512;
    do {
        if ((f.dwFileAttributes &
             (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_REPARSE_POINT)) ||
            f.nFileSizeHigh || f.nFileSizeLow > 131072)
            continue;
        Json j = jsonfile(base + f.cFileName);
        auto path = replace(j.get(L"installed_path").val, L"/", L"\\");
        if (path.size() < 4 || path[1] != ':' || !localPath(path))
            continue;
        auto k = lc(norm(path));
        auto r = parseLink(j.get(L"source").val);
        if (!r.valid() || (out.count(k) && j.get(L"checked_at").val <= last[k]))
            continue;
        S upstream = j.get(L"skillPath").val;
        if (!upstream.empty()) {
            r.path = upstream;
            if (!r.valid())
                continue;
        }
        r.installedVersion = plainVersion(j.get(L"version").val);
        if (objectId(j.get(L"commit").val))
            r.installedCommit = lc(j.get(L"commit").val);
        auto fingerprint = j.get(L"skill_md_sha256").val;
        if (objectId(fingerprint, 64))
            r.installedFile = lc(fingerprint);
        r.evidence = L"安装记录";
        last[k] = j.get(L"checked_at").val;
        out[k] = r;
    } while (--budget && FindNextFileW(h, &f));
    FindClose(h);
    return out;
}
} // namespace SkillUpdates
