#pragma once
#include "base.h"
#include "release_key.h"
#include <bcrypt.h>
#include <winhttp.h>
#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif
#include <atomic>
#include <memory>
#ifndef SHIQIAO_VERSION
#define SHIQIAO_VERSION "1.0.0"
#endif
namespace Updates {
using Bytes = std::string;
static constexpr UINT message = WM_APP + 21;
static const S repo = L"/angery1/Shiqiao";
static S fullUrl() {
    return L"https://github.com" + repo;
}
static Bytes hex(const Bytes &data) {
    Bytes out;
    out.reserve(data.size() * 2);
    const char *digits = "0123456789abcdef";
    for (unsigned char x : data) {
        out += digits[x >> 4];
        out += digits[x & 15];
    }
    return out;
}
static Bytes unhex(const Bytes &s) {
    if (s.size() % 2)
        return {};
    auto n = [](char a) { return a >= '0' && a <= '9' ? a - '0' : a >= 'a' && a <= 'f' ? a - 'a' + 10 : -1; };
    Bytes r;
    for (size_t i = 0; i < s.size(); i += 2) {
        int a = n(s[i]), b = n(s[i + 1]);
        if (a < 0 || b < 0)
            return {};
        r.push_back((char)(a * 16 + b));
    }
    return r;
}
static Bytes sha256(const Bytes &data) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        return {};
    Bytes digest(32, 0);
    bool pass = BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0 &&
                BCryptHashData(hash, (PUCHAR)data.data(), (ULONG)data.size(), 0) == 0 &&
                BCryptFinishHash(hash, (PUCHAR)digest.data(), 32, 0) == 0;
    if (hash)
        BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    return pass ? digest : Bytes();
}
static bool verify(const Bytes &payload, const Bytes &sig) {
    Bytes mod = unhex(publicModulus), d = sha256(payload);
    if (mod.size() != 384 || sig.size() != 384 || d.size() != 32)
        return false;
    BCRYPT_RSAKEY_BLOB info{BCRYPT_RSAPUBLIC_MAGIC, 3072, 3, 384, 0, 0};
    Bytes keyBlob((const char *)&info, sizeof(info));
    keyBlob.append("\x01\x00\x01", 3);
    keyBlob += mod;
    BCRYPT_ALG_HANDLE a = nullptr;
    BCRYPT_KEY_HANDLE k = nullptr;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_RSA_ALGORITHM, nullptr, 0) != 0)
        return false;
    BCRYPT_PKCS1_PADDING_INFO padding{BCRYPT_SHA256_ALGORITHM};
    bool good = BCryptImportKeyPair(a, nullptr, BCRYPT_RSAPUBLIC_BLOB, &k, (PUCHAR)keyBlob.data(),
                                    (ULONG)keyBlob.size(), 0) == 0 &&
                BCryptVerifySignature(k, &padding, (PUCHAR)d.data(), (ULONG)d.size(), (PUCHAR)sig.data(),
                                      (ULONG)sig.size(), BCRYPT_PAD_PKCS1) == 0;
    if (k)
        BCryptDestroyKey(k);
    BCryptCloseAlgorithmProvider(a, 0);
    return good;
}
static long long version(const Bytes &x) {
    if (x.empty() || x.size() > 14)
        return -1;
    int dot = 0, j = 0;
    long long r = 0, v = 0;
    for (char a : x) {
        if (a == '.') {
            if (!j || ++dot > 2)
                return -1;
            r = r * 10000 + v;
            j = 0;
            v = 0;
        } else {
            if (a < '0' || a > '9' || ++j > 4)
                return -1;
            v = v * 10 + a - '0';
        }
    }
    return dot == 2 && j ? r * 10000 + v : -1;
}
struct Release {
    Bytes ver, digest, body, signedManifest;
    DWORD length = 0;
    bool parse(const Bytes &manifest) {
        if (manifest.size() > 2048 || manifest.size() < 825)
            return false;
        size_t at = 0;
        auto next = [&]() -> Bytes {
            auto j = manifest.find('\n', at);
            if (j == Bytes::npos)
                return {};
            auto r = manifest.substr(at, j - at);
            at = j + 1;
            return r;
        };
        if (next() != "SHIQIAO1")
            return false;
        ver = next();
        digest = next();
        auto sz = next();
        Bytes signedPart = manifest.substr(0, at), sig = next();
        if (at != manifest.size() || version(ver) < 0 || unhex(digest).size() != 32 || sz.empty() ||
            sz.size() > 8)
            return false;
        length = 0;
        for (char c : sz) {
            if (c < '0' || c > '9')
                return false;
            length = length * 10 + c - '0';
        }
        if (length <= 65536 || length > 16777216 || !verify(signedPart, unhex(sig)))
            return false;
        signedManifest = manifest;
        return true;
    }
    bool matches() const {
        return body.size() == length && body.size() > 2 && body[0] == 'M' && body[1] == 'Z' &&
               hex(sha256(body)) == digest;
    }
};
struct Http {
    HINTERNET h;
    Http(HINTERNET arg) : h(arg) {}
    ~Http() {
        if (h)
            WinHttpCloseHandle(h);
    }
};
static bool download(const S &path, DWORD max, Bytes &result) {
    result.clear();
    Http s = WinHttpOpen(L"Shiqiao/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                         WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s.h)
        return false;
    WinHttpSetTimeouts(s.h, 4000, 6000, 7000, 12000);
    Http c = WinHttpConnect(s.h, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!c.h)
        return false;
    Http r = WinHttpOpenRequest(c.h, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);
    if (!r.h)
        return false;
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    if (!WinHttpSetOption(r.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)))
        return false;
    DWORD off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    WinHttpSetOption(r.h, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off));
    if (!WinHttpSendRequest(r.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(r.h, nullptr))
        return false;
    DWORD status = 0, n = sizeof(status);
    if (!WinHttpQueryHeaders(r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &n, WINHTTP_NO_HEADER_INDEX) ||
        status != 200)
        return false;
    char buf[32768];
    for (;;) {
        DWORD got = 0;
        if (!WinHttpReadData(r.h, buf, sizeof(buf), &got))
            return false;
        if (!got)
            break;
        if (result.size() + got > max)
            return false;
        result.append(buf, got);
    }
    return !result.empty();
}
enum State { Offline, Rejected, Latest, Ready, NoWrite };
struct Reply {
    State status = Offline;
    Release release;
};
static Reply check() {
    Reply r;
    Bytes m;
    if (!download(repo + L"/releases/latest/download/Shiqiao.update", 2048, m))
        return r;
    if (!r.release.parse(m)) {
        r.status = Rejected;
        return r;
    }
    if (version(r.release.ver) <= version(SHIQIAO_VERSION)) {
        r.status = Latest;
        return r;
    }
    if (!download(repo + L"/releases/download/v" + wide(r.release.ver) + L"/Shiqiao.exe", r.release.length,
                  r.release.body))
        return r;
    r.status = r.release.matches() ? Ready : Rejected;
    return r;
}
// The window message is only a notification. Never accept a pointer in its parameters.
static std::atomic<Reply *> completed{nullptr};
static DWORD WINAPI worker(void *hwnd) {
    // No UI data, filesystem paths, credentials, or skill names enter a request.
    completed.store(new Reply(check()));
    if (!PostMessageW((HWND)hwnd, message, 0, 0))
        delete completed.exchange(nullptr);
    return 0;
}
static bool begin(HWND hwnd) {
    HANDLE workerThread = CreateThread(nullptr, 0, worker, hwnd, 0, nullptr);
    if (!workerThread)
        return false;
    CloseHandle(workerThread);
    return true;
}
static bool install(const Release &r) {
    Release signedInfo;
    if (!signedInfo.parse(r.signedManifest) || signedInfo.ver != r.ver || signedInfo.digest != r.digest ||
        signedInfo.length != r.length || !r.matches() || version(r.ver) <= version(SHIQIAO_VERSION))
        return false;
    wchar_t mod[32768];
    DWORD n = GetModuleFileNameW(nullptr, mod, 32768);
    if (!n || n >= 32768)
        return false;
    S exe = mod;
    if (!localPath(exe))
        return false;
    S temp = exe + L".new-" + num((int)GetCurrentProcessId());
    S backup = exe + L"." + wide(SHIQIAO_VERSION) + L".bak";
    if (exists(backup))
        backup += L"-" + num((int)GetCurrentProcessId());
    HANDLE f = CreateFileW(temp.c_str(), GENERIC_READ | GENERIC_WRITE | DELETE, FILE_SHARE_READ, nullptr,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = WriteFile(f, r.body.data(), r.length, &written, nullptr) && written == r.length &&
              FlushFileBuffers(f);
    if (ok) {
        SetFilePointer(f, 0, nullptr, FILE_BEGIN);
        Bytes checkData(r.length, 0);
        DWORD read = 0;
        ok = ReadFile(f, &checkData[0], r.length, &read, nullptr) && read == r.length &&
             hex(sha256(checkData)) == r.digest;
    }
    if (ok && MoveFileExW(exe.c_str(), backup.c_str(), MOVEFILE_WRITE_THROUGH)) {
        size_t size = sizeof(FILE_RENAME_INFO) + exe.size() * sizeof(wchar_t);
        std::vector<BYTE> renameBuffer(size, 0);
        auto *info = (FILE_RENAME_INFO *)renameBuffer.data();
        info->ReplaceIfExists = FALSE;
        info->FileNameLength = (DWORD)exe.size() * sizeof(wchar_t);
        memcpy(info->FileName, exe.data(), info->FileNameLength);
        ok = SetFileInformationByHandle(f, FileRenameInfo, info, (DWORD)size) != 0;
        if (!ok)
            MoveFileExW(backup.c_str(), exe.c_str(), MOVEFILE_WRITE_THROUGH);
    } else
        ok = false;
    if (!ok) {
        FILE_DISPOSITION_INFO disp{TRUE};
        SetFileInformationByHandle(f, FileDispositionInfo, &disp, sizeof(disp));
    }
    CloseHandle(f);
    return ok;
}
} // namespace Updates
