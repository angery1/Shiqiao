#include "graphics.h"
#include <cstdio>
#pragma pack(push, 1)
struct Entry {
    BYTE w, h, col, res;
    WORD planes, bits;
    DWORD len, offset;
};
#pragma pack(pop)
int main() {
    GdiplusStartupInput s;
    ULONG_PTR id;
    GdiplusStartup(&id, &s, nullptr);
    int sizes[] = {16, 20, 24, 32, 48, 64, 128, 256};
    FILE *f = fopen("Shiqiao.ico", "wb");
    if (!f)
        return 1;
    WORD h[] = {0, 1, 8};
    fwrite(h, 1, 6, f);
    Entry entries[8]{};
    fwrite(entries, sizeof(entries), 1, f);
    CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    int ix = 0;
    for (int n : sizes) {
        DWORD off = (DWORD)ftell(f);
        auto &e = entries[ix++];
        e = Entry{(BYTE)n, (BYTE)n, 0, 0, 1, 32, 0, off};
        Bitmap b(n, n, PixelFormat32bppARGB);
        {
            Graphics g(&b);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(PixelOffsetModeHalf);
            g.Clear(Color(0, 0, 0, 0));
            logo(g, .05f * n, .05f * n, .9f * n);
        }
        if (n >= 64) {
            IStream *stream = nullptr;
            if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream)) || b.Save(stream, &png, nullptr) != Ok)
                return 2;
            STATSTG st{};
            stream->Stat(&st, STATFLAG_NONAME);
            HGLOBAL buf = nullptr;
            GetHGlobalFromStream(stream, &buf);
            auto data = GlobalLock(buf);
            e.len = st.cbSize.LowPart;
            fwrite(data, e.len, 1, f);
            GlobalUnlock(buf);
            stream->Release();
            continue;
        }
        BITMAPINFOHEADER bh{};
        bh.biSize = 40;
        bh.biWidth = n;
        bh.biHeight = 2 * n;
        bh.biPlanes = 1;
        bh.biBitCount = 32;
        bh.biSizeImage = 4 * n * n;
        fwrite(&bh, 40, 1, f);
        BitmapData data;
        Rect area{0, 0, n, n};
        b.LockBits(&area, ImageLockModeRead, PixelFormat32bppARGB, &data);
        for (int i = n - 1; i >= 0; i--)
            fwrite((BYTE *)data.Scan0 + data.Stride * i, n * 4, 1, f);
        b.UnlockBits(&data);
        for (int i = 0; i < (n + 31) / 32 * 4 * n; i++)
            fputc(0, f);
        e.len = (DWORD)ftell(f) - off;
    }
    fseek(f, 6, SEEK_SET);
    fwrite(entries, sizeof(entries), 1, f);
    fclose(f);
    GdiplusShutdown(id);
}
