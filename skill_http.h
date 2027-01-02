#pragma once
#include "skill_catalog.h"

namespace SkillUpdates {
using Bytes = Updates::Bytes;
struct Response {
    int status = 0;
    Bytes body;
};
inline S failure(int status) {
    if (status == 404 || status == 410)
        return L"找不到公开文件。请核对仓库、分支和技能目录。";
    if (status == 403 || status == 429)
        return L"GitHub 限制访问，请稍后再试。";
    if (status == 401)
        return L"此来源需要登录，仅支持公开仓库。";
    if (status == -1)
        return L"超过本轮请求预算，请稍后单独检查。";
    if (status == -2)
        return L"文件过大，无法完整核对。";
    if (status == -4)
        return L"无法写入临时文件，请检查磁盘空间。";
    if (status == -3)
        return L"已停止，未完成的项目可重新检查。";
    if (status >= 300 && status < 400)
        return L"地址已重定向，请重新设置来源。";
    if (status > 0)
        return L"GitHub 暂不可用（HTTP " + num(status) + L"），请稍后重试。";
    return L"网络连接失败，请检查网络后重试。";
}
// A user-requested session. No credential lookups, cookies, executable downloads,
// proxy configuration changes or cross-host redirects. All requests are GET.
struct Client {
    std::atomic<bool> &cancel;
    Updates::Http session{nullptr}, raw{nullptr}, api{nullptr}, packages{nullptr};
    int remaining = 52, denied = 0;
    ULONGLONG started = GetTickCount64();
    explicit Client(std::atomic<bool> &stop) : cancel(stop) {}
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;
    Response request(bool tree, const S &resource, DWORD maximum, HANDLE output = nullptr) {
        if (cancel)
            return {-3, {}};
        if (tree && denied)
            return {denied, {}};
        if (--remaining < 0 || GetTickCount64() - started > 90000)
            return {-1, {}};
        if (!session.h) {
            session.h = WinHttpOpen(L"Shiqiao-SkillCheck/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (!session.h)
                return {};
            WinHttpSetTimeouts(session.h, 4000, 5000, 5000, 7000);
        }
        auto &conn = output ? packages : tree ? api : raw;
        if (!conn.h)
            conn.h = WinHttpConnect(session.h,
                                    output ? L"codeload.github.com"
                                    : tree ? L"api.github.com"
                                           : L"raw.githubusercontent.com",
                                    INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (!conn.h)
            return {};
        Updates::Http req(WinHttpOpenRequest(conn.h, L"GET", resource.c_str(), nullptr, WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH));
        DWORD off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_REDIRECTS;
        if (!req.h || !WinHttpSetOption(req.h, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off)))
            return {};
#ifdef WINHTTP_OPTION_DECOMPRESSION
        DWORD gzip = WINHTTP_DECOMPRESSION_FLAG_GZIP | WINHTTP_DECOMPRESSION_FLAG_DEFLATE;
        WinHttpSetOption(req.h, WINHTTP_OPTION_DECOMPRESSION, &gzip, sizeof(gzip));
#endif
        if (cancel ||
            !WinHttpSendRequest(req.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(req.h, nullptr))
            return {};
        DWORD status = 0, size = sizeof(status);
        if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
            return {};
        if (tree && (status == 403 || status == 429))
            denied = (int)status;
        if (status != 200)
            return {(int)status, {}};
        Bytes body;
        DWORD total = 0;
        char block[32768];
        while (!cancel) {
            DWORD n = 0;
            if (!WinHttpReadData(req.h, block, sizeof(block), &n))
                return {};
            if (!n)
                return !total ? Response{} : Response{200, std::move(body)};
            if (n > maximum - total)
                return {-2, {}};
            if (GetTickCount64() - started > (output ? 180000 : 90000))
                return {-1, {}};
            total += n;
            if (output) {
                DWORD saved = 0;
                if (!WriteFile(output, block, n, &saved, nullptr) || saved != n)
                    return {-4, {}};
            } else
                body.append(block, n);
        }
        return {-3, {}};
    }
    int download(const Origin &src, HANDLE file, bool tag = false) {
        if (!src.valid() || !file || file == INVALID_HANDLE_VALUE)
            return -4;
        // Tags must not resolve to a same-named branch.
        const S route = tag ? L"/zip/refs/tags/" : L"/zip/";
        return request(false, L"/" + src.repo + route + src.ref, 128 * 1024 * 1024, file).status;
    }
};
inline bool validUtf8(const Bytes &b) {
    return !b.empty() && b.find('\0') == Bytes::npos &&
           MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, b.data(), (int)b.size(), nullptr, 0) > 0;
}
inline bool fileBytes(const S &path, Bytes &data, DWORD maximum) {
    if (!regularFile(path))
        return false;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    BY_HANDLE_FILE_INFORMATION info{};
    bool ok = GetFileInformationByHandle(f, &info) && !info.nFileSizeHigh && info.nFileSizeLow <= maximum &&
              !(info.dwFileAttributes &
                (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_OFFLINE));
    if (ok) {
        DWORD n = 0;
        data.resize(info.nFileSizeLow);
        ok =
            data.empty() || (ReadFile(f, &data[0], info.nFileSizeLow, &n, nullptr) && n == info.nFileSizeLow);
    }
    CloseHandle(f);
    return ok;
}
// Standard Git blob object IDs are used only to match public tree entries.
// They do not authorize an installation or validate executable code.
inline S blobId(const Bytes &bytes) {
    BCRYPT_ALG_HANDLE provider{};
    if (BCryptOpenAlgorithmProvider(&provider, BCRYPT_SHA1_ALGORITHM, nullptr, 0) != 0)
        return {};
    Bytes prefix = "blob " + std::to_string(bytes.size()) + '\0', hash(20, 0);
    BCRYPT_HASH_HANDLE h{};
    bool ok = BCryptCreateHash(provider, &h, nullptr, 0, nullptr, 0, 0) == 0 &&
              BCryptHashData(h, (PUCHAR)prefix.data(), (ULONG)prefix.size(), 0) == 0 &&
              BCryptHashData(h, (PUCHAR)bytes.data(), (ULONG)bytes.size(), 0) == 0 &&
              BCryptFinishHash(h, (PUCHAR)hash.data(), (ULONG)hash.size(), 0) == 0;
    if (h)
        BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(provider, 0);
    return ok ? wide(Updates::hex(hash)) : S();
}
inline Bytes normalizeLines(const Bytes &b) {
    if (b.find("\r\n") == Bytes::npos || !validUtf8(b))
        return b;
    Bytes out;
    out.reserve(b.size());
    for (size_t i = 0; i < b.size(); ++i)
        if (b[i] != '\r' || i + 1 == b.size() || b[i + 1] != '\n')
            out += b[i];
    return out;
}
inline bool sameBlob(const Bytes &local, const S &oid) {
    if (!objectId(oid))
        return false;
    if (blobId(local) == oid)
        return true;
    if (local.find("\r\n") != Bytes::npos && validUtf8(local))
        return blobId(normalizeLines(local)) == oid;
    return false;
}
} // namespace SkillUpdates
