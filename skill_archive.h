#pragma once
#include "skill_http.h"
#include <zlib.h>

// Narrow reader for GitHub source ZIPs. No shell, subprocess, embedded installer,
// path supplied by an archive outside the selected directory, or archive extraction API.
namespace SkillUpdates {
inline bool installPath(const S &relative) {
    if (!validPath(relative) || relative.size() > 235)
        return false;
    for (auto &part : split(lc(relative), L'/')) {
        S stem = trim(part.substr(0, part.find(L'.')));
        if (part == L".git" || part == L".svn" || part == L".hg" || part == L".github" ||
            part == L".shiqiao" || stem == L"nul" || stem == L"prn" || stem == L"aux" || stem == L"con" ||
            (stem.size() == 4 && (starts(stem, L"com") || starts(stem, L"lpt")) &&
             S(L"0123456789¹²³").find(stem.back()) != S::npos))
            return false;
    }
    for (auto ext : {L".lnk", L".url", L".scf", L".exe", L".dll", L".msi", L".com", L".scr", L".sys"})
        if (ends(lc(relative), ext))
            return false;
    return true;
}
struct OwnedHandle {
    HANDLE h = INVALID_HANDLE_VALUE;
    OwnedHandle() = default;
    explicit OwnedHandle(HANDLE value) : h(value) {}
    OwnedHandle(const OwnedHandle &) = delete;
    OwnedHandle &operator=(const OwnedHandle &) = delete;
    ~OwnedHandle() { close(); }
    void close() {
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
    }
    bool valid() const { return h != INVALID_HANDLE_VALUE; }
};
struct ZipItem {
    DWORD offset, size, packed, checksum;
    unsigned method;
    Bytes name;
};
struct Archive {
    HANDLE handle;
    DWORD length = 0, central = 0;
    S commit;
    std::map<S, ZipItem> items;
    explicit Archive(HANDLE h) : handle(h) {}
    static DWORD word(const Bytes &b, size_t i) { return BYTE(b[i]) | (DWORD(BYTE(b[i + 1])) << 8); }
    static DWORD dword(const Bytes &b, size_t i) { return word(b, i) | (word(b, i + 2) << 16); }
    bool read(DWORD position, DWORD size, Bytes &b) const {
        if (position > length || size > length - position)
            return false;
        LARGE_INTEGER at{};
        at.QuadPart = position;
        if (!SetFilePointerEx(handle, at, nullptr, FILE_BEGIN))
            return false;
        b.resize(size);
        DWORD got = 0;
        return size == 0 || (ReadFile(handle, &b[0], size, &got, nullptr) && got == size);
    }
    // The scope is the validated public SKILL.md or Antigravity plugin manifest.
    bool open(const S &scope, bool plugin, std::atomic<bool> &stop) {
        LARGE_INTEGER size{};
        if (!GetFileSizeEx(handle, &size) || size.QuadPart < 62 || size.QuadPart > 128LL * 1024 * 1024 ||
            !validPath(scope) || leaf(scope) != (plugin ? L"plugin.json" : L"SKILL.md"))
            return false;
        length = DWORD(size.QuadPart);
        Bytes end;
        // A source archive from codeload contains its exact commit in the ZIP comment.
        if (!read(length - 62, 62, end) || dword(end, 0) != 0x06054b50 || dword(end, 4) ||
            word(end, 8) != word(end, 10) || word(end, 20) != 40 || !objectId(commit = wide(end.substr(22))))
            return false;
        DWORD count = word(end, 10), sizeOfIndex = dword(end, 12);
        central = dword(end, 16);
        if (!count || count > 40000 || central > length - 62 || sizeOfIndex != length - 62 - central ||
            sizeOfIndex > 12 * 1024 * 1024)
            return false;
        Bytes index;
        if (!read(central, sizeOfIndex, index))
            return false;
        S root, folder = parent(scope);
        const bool platform = plugin && leaf(folder) == L".antigravity-plugin";
        if (platform)
            folder = parent(folder);
        S prefix = folder.empty() ? S() : folder + L"/";
        std::set<S> paths;
        U64 expanded = 0;
        size_t pos = 0;
        for (DWORD i = 0; i < count; ++i) {
            if (stop || pos + 46 > index.size() || dword(index, pos) != 0x02014b50)
                return false;
            size_t n = word(index, pos + 28), extra = word(index, pos + 30), comment = word(index, pos + 32);
            if (!n || n > 2048 || pos + 46 + n + extra + comment > index.size() || word(index, pos + 34))
                return false;
            ZipItem z{dword(index, pos + 42), dword(index, pos + 24), dword(index, pos + 20),
                      dword(index, pos + 16), word(index, pos + 10),  index.substr(pos + 46, n)};
            DWORD mode = (dword(index, pos + 38) >> 16) & 0170000;
            DWORD flags = word(index, pos + 8);
            pos += 46 + n + extra + comment;
            if (!validUtf8(z.name))
                return false;
            S name = wide(z.name);
            auto slash = name.find(L'/');
            if (slash == S::npos || !slash)
                return false;
            if (root.empty()) {
                root = name.substr(0, slash + 1);
                if (!safeSegment(root.substr(0, slash)))
                    return false;
            }
            if (!starts(name, root))
                return false;
            if (!starts(name, root + prefix) || ends(name, L"/"))
                continue;
            S rel = name.substr(root.size() + prefix.size());
            if (plugin) {
                // Antigravity's loose plugin directory has a platform-specific
                // manifest and a minimal payload. Do not install another host's hooks.
                if (name == root + scope)
                    rel = L"plugin.json";
                else if (!(starts(rel, L"skills/") || starts(rel, L"assets/") || rel == L"LICENSE" ||
                           rel == L"gemini-extension.json"))
                    continue;
            } else if (starts(rel, L".github/"))
                continue;
            if (!installPath(rel) || !paths.insert(lc(rel)).second || (mode && mode != 0100000) ||
                (flags & ~2048u) || (z.method != 0 && z.method != 8) || z.offset >= central ||
                z.size > 24 * 1024 * 1024 || z.packed > 25 * 1024 * 1024 || items.size() >= 24576)
                return false;
            expanded += z.size;
            if (expanded > 192ULL * 1024 * 1024)
                return false;
            items.emplace(std::move(rel), std::move(z));
        }
        return pos == index.size() && items.count(plugin ? L"plugin.json" : L"SKILL.md");
    }
    bool unpack(const ZipItem &z, Bytes &out) const {
        Bytes head, localName, data;
        if (!read(z.offset, 30, head) || dword(head, 0) != 0x04034b50 || (word(head, 6) & ~2048u) ||
            word(head, 8) != z.method || dword(head, 14) != z.checksum || dword(head, 18) != z.packed ||
            dword(head, 22) != z.size || word(head, 26) != z.name.size() ||
            !read(z.offset + 30, word(head, 26), localName) || localName != z.name)
            return false;
        DWORD at = z.offset + 30 + word(head, 26) + word(head, 28);
        if (at > central || z.packed > central - at || !read(at, z.packed, data))
            return false;
        if (!z.method)
            out.swap(data);
        else {
            out.resize(z.size + 1);
            z_stream stream{};
            stream.next_in = reinterpret_cast<Bytef *>(&data[0]);
            stream.avail_in = z.packed;
            stream.next_out = reinterpret_cast<Bytef *>(&out[0]);
            stream.avail_out = z.size + 1;
            if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
                return false;
            bool ok = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_out == z.size &&
                      stream.total_in == z.packed;
            inflateEnd(&stream);
            if (!ok)
                return false;
            out.resize(z.size);
        }
        return out.size() == z.size &&
               crc32(0, reinterpret_cast<const Bytef *>(out.data()), z.size) == z.checksum;
    }
};
} // namespace SkillUpdates
