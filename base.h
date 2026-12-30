#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <cstdint>
#include <utility>
using S = std::wstring;
using V = std::vector<S>;
using Dict = std::map<S, S>;
using U64 = unsigned long long;
inline S num(int n) {
    return std::to_wstring(n);
}
inline S lc(S s) {
    if (!s.empty())
        CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}
inline S trim(const S &s) {
    auto a = s.find_first_not_of(L" \r\n\t\ufeff"), b = s.find_last_not_of(L" \r\n\t\ufeff");
    return a == S::npos ? L"" : s.substr(a, b - a + 1);
}
inline bool has(const S &s, const S &sub) {
    return s.find(sub) != S::npos;
}
inline bool starts(const S &s, const S &p) {
    return s.compare(0, p.size(), p) == 0;
}
inline bool ends(const S &s, const S &p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
inline S replace(S s, const S &a, const S &b) {
    size_t p = 0;
    while ((p = s.find(a, p)) != S::npos) {
        s.replace(p, a.size(), b);
        p += b.size();
    }
    return s;
}
inline S flat(const S &s) {
    S out;
    bool sp = false;
    for (auto c : s) {
        if (c <= 32 || c == 0xFEFF) {
            sp = !out.empty();
            continue;
        }
        if (sp)
            out += L' ';
        sp = false;
        out += c;
    }
    return out;
}
inline V split(const S &s, wchar_t delim) {
    V out;
    size_t last = 0, pos;
    while ((pos = s.find(delim, last)) != S::npos) {
        out.push_back(s.substr(last, pos - last));
        last = pos + 1;
    }
    out.push_back(s.substr(last));
    return out;
}
inline S parent(const S &p) {
    auto n = p.find_last_of(L"\\/");
    return n == S::npos ? S() : p.substr(0, n);
}
inline S leaf(const S &p) {
    return p.substr(p.find_last_of(L"\\/") + 1);
}
inline S env(const wchar_t *key) {
    wchar_t v[32768] = {};
    DWORD n = GetEnvironmentVariableW(key, v, 32768);
    return n && n < 32768 ? v : L"";
}
inline S home() {
    return env(L"USERPROFILE");
}
inline S norm(S p) {
    p = replace(trim(p), L"/", L"\\");
    if (starts(p, L"~\\"))
        p = home() + p.substr(1);
    wchar_t buf[32768];
    DWORD n = GetFullPathNameW(p.c_str(), 32768, buf, nullptr);
    if (n > 0 && n < 32768)
        p = buf;
    while (p.size() > 3 && p.back() == L'\\')
        p.pop_back();
    return p;
}
inline bool localPath(const S &p) {
    return p.size() >= 3 && iswalpha(p[0]) && p[1] == L':' && p[2] == L'\\' &&
           GetDriveTypeW(p.substr(0, 3).c_str()) != DRIVE_REMOTE;
}
inline bool exists(const S &p) {
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
inline bool folder(const S &p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
inline std::string utf8(const S &s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string b(n, 0);
    if (n)
        WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &b[0], n, nullptr, nullptr);
    return b;
}
inline S wide(const std::string &b) {
    int n = MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), nullptr, 0);
    S r(n, 0);
    if (n)
        MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), &r[0], n);
    if (!r.empty() && r[0] == 0xFEFF)
        r.erase(0, 1);
    return r;
}
inline S readText(const S &p, DWORD limit = 131072, U64 *stamp = nullptr) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return L"";
    if (stamp) {
        FILETIME t{};
        GetFileTime(f, nullptr, nullptr, &t);
        *stamp = ((U64)t.dwHighDateTime << 32) | t.dwLowDateTime;
    }
    DWORD n = 0;
    std::string bytes(std::min(limit, GetFileSize(f, nullptr)), 0);
    if (!bytes.empty())
        ReadFile(f, &bytes[0], (DWORD)bytes.size(), &n, nullptr);
    CloseHandle(f);
    bytes.resize(n);
    if (n >= 2 && (BYTE)bytes[0] == 255 && (BYTE)bytes[1] == 254)
        return S((wchar_t *)(bytes.data() + 2), (n - 2) / 2);
    return wide(bytes);
}
inline bool writeText(const S &p, const S &data) {
    std::string b = utf8(data);
    HANDLE f =
        CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = WriteFile(f, b.data(), (DWORD)b.size(), &written, nullptr) && written == b.size();
    CloseHandle(f);
    return ok;
}
inline V dirs(const S &p) {
    V out;
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileExW((p + L"\\*").c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, 0);
    if (f == INVALID_HANDLE_VALUE)
        return out;
    do {
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            S n = d.cFileName;
            if (n != L"." && n != L".." && n != L".git" && n != L"node_modules" && n != L".venv" &&
                n != L"__pycache__")
                out.push_back(n);
        }
    } while (FindNextFileW(f, &d));
    FindClose(f);
    return out;
}
inline S canonicalDir(const S &p) {
    HANDLE f = CreateFileW(p.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return L"";
    wchar_t v[32768];
    DWORD n = GetFinalPathNameByHandleW(f, v, 32768, FILE_NAME_NORMALIZED);
    CloseHandle(f);
    if (!n || n >= 32768)
        return L"";
    S out = v;
    return starts(out, L"\\\\?\\") ? out.substr(4) : out;
}
inline S dateStr(U64 t) {
    if (!t)
        return L"未知";
    FILETIME f{(DWORD)t, (DWORD)(t >> 32)}, l{};
    SYSTEMTIME s{};
    if (!FileTimeToLocalFileTime(&f, &l) || !FileTimeToSystemTime(&l, &s))
        return L"未知";
    wchar_t b[48];
    swprintf(b, 48, L"%04d-%02d-%02d  %02d:%02d", s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute);
    return b;
}
inline S unescape(const S &s) {
    S o;
    for (size_t i = 0; i < s.size(); i++) {
        wchar_t c = s[i];
        if (c != L'\\' || i + 1 == s.size()) {
            o += c;
            continue;
        }
        c = s[++i];
        if (c == L'n' || c == L't' || c == L'r')
            o += L' ';
        else if (c == L'u' && i + 4 < s.size()) {
            o += (wchar_t)wcstoul(s.substr(i + 1, 4).c_str(), nullptr, 16);
            i += 4;
        } else if (c == L'\\' || c == L'"' || c == L'/')
            o += c;
        else {
            o += L'\\';
            o += c;
        }
    }
    return o;
}
inline S scalar(S v) {
    v = trim(v);
    if (v.size() > 1 && (v[0] == L'"' || v[0] == L'\'')) {
        auto i = v.find_last_of(v[0]);
        if (i != 0)
            return v[0] == L'"' ? unescape(v.substr(1, i - 1)) : replace(v.substr(1, i - 1), L"''", L"'");
    }
    size_t n = v.find(L" #");
    if (n != S::npos)
        v = trim(v.substr(0, n));
    return v;
}
// Parse scalar front matter and optional interface labels. Never evaluate YAML tags.
inline Dict fields(const S &text, bool ui = false) {
    V lines = split(text, L'\n');
    Dict out;
    bool started = !ui && lines.size() && trim(lines[0]) == L"---";
    if (!ui && !started)
        return out;
    bool iface = false;
    for (size_t i = started ? 1 : 0; i < lines.size() && i < 300; i++) {
        S t = trim(lines[i]);
        if (t.empty() || t[0] == L'#')
            continue;
        if (t == L"---" || t == L"...")
            break;
        auto ind = lines[i].find_first_not_of(L" \t");
        if (ui && ind == 0) {
            iface = t == L"interface:";
            continue;
        }
        if ((ui && !iface) || (!ui && ind != 0))
            continue;
        size_t sep = t.find(L':');
        if (sep == S::npos)
            continue;
        S k = trim(t.substr(0, sep)), v = trim(t.substr(sep + 1));
        if (k != L"name" && k != L"description" && k != L"display_name" && k != L"short_description" &&
            k != L"default_prompt" && k != L"user-invocable")
            continue;
        if (!v.empty() && (v[0] == L'>' || v[0] == L'|'))
            v = L"";
        while (i + 1 < lines.size() && i < 300) {
            S u = trim(lines[i + 1]);
            if (u.empty()) {
                i++;
                continue;
            }
            if (lines[i + 1].find_first_not_of(L" \t") <= ind)
                break;
            if (u[0] != L'#') {
                if (!v.empty())
                    v += L" ";
                v += u;
            }
            i++;
        }
        out[k] = flat(scalar(v));
    }
    return out;
}
// Read the literal objects and arrays used in local plugin manifests.
struct Json {
    S val;
    std::map<S, Json> obj;
    std::vector<Json> arr;
    const Json &get(const S &k) const {
        static const Json none;
        auto i = obj.find(k);
        return i == obj.end() ? none : i->second;
    }
};
class Reader {
    const S &t;
    size_t i = 0;
    wchar_t peek() {
        while (i < t.size() && t[i] <= 32)
            ++i;
        return i < t.size() ? t[i] : 0;
    }
    S str() {
        if (peek() != L'"')
            return L"";
        size_t a = ++i;
        while (i < t.size() && t[i] != L'"') {
            if (t[i] == L'\\' && i + 1 < t.size())
                ++i;
            ++i;
        }
        S s = unescape(t.substr(a, i - a));
        if (i < t.size())
            ++i;
        return s;
    }

  public:
    explicit Reader(const S &src) : t(src) {}
    Json parse(int depth = 0) {
        Json r;
        auto c = peek();
        if (!c || depth > 30)
            return r;
        if (c == L'{' || c == L'[') {
            ++i;
            while (peek() && peek() != L'}' && peek() != L']') {
                size_t before = i;
                if (c == L'{') {
                    auto k = str();
                    if (peek() != L':')
                        break;
                    i++;
                    r.obj[k] = parse(depth + 1);
                } else
                    r.arr.emplace_back(parse(depth + 1));
                if (i <= before || peek() != L',')
                    break;
                ++i;
            }
            if (peek() == L']' || peek() == L'}')
                ++i;
        } else if (c == L'"')
            r.val = str();
        else {
            size_t a = i;
            while (i < t.size() && t[i] > 32 && t[i] != L',' && t[i] != L'}' && t[i] != L']')
                ++i;
            r.val = t.substr(a, i - a);
        }
        return r;
    }
};
inline Json jsonfile(const S &p) {
    return Reader(readText(p, 2 * 1024 * 1024)).parse();
}
