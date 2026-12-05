#include "packer.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <sstream>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb_image.h"
#include "../third_party/stb_image_write.h"

namespace {

struct Img {
    std::vector<unsigned char> px; // RGBA
    int w = 0, h = 0;
};

void MakeDir(const std::string& p) {
#ifdef _WIN32
    _mkdir(p.c_str());
#else
    mkdir(p.c_str(), 0755);
#endif
}

// resize RGBA with box-ish bilinear sampling, keeps alpha
void ResizeRGBA(const unsigned char* src, int sw, int sh,
                unsigned char* dst, int dw, int dh) {
    for (int y = 0; y < dh; ++y) {
        float fy = (y + 0.5f) * sh / dh - 0.5f;
        int y0 = (int)floorf(fy); float wy = fy - y0;
        int y1 = std::min(y0 + 1, sh - 1); if (y0 < 0) y0 = 0;
        for (int x = 0; x < dw; ++x) {
            float fx = (x + 0.5f) * sw / dw - 0.5f;
            int x0 = (int)floorf(fx); float wx = fx - x0;
            int x1 = std::min(x0 + 1, sw - 1); if (x0 < 0) x0 = 0;
            for (int c = 0; c < 4; ++c) {
                float v =
                    src[(y0 * sw + x0) * 4 + c] * (1 - wx) * (1 - wy) +
                    src[(y0 * sw + x1) * 4 + c] * wx       * (1 - wy) +
                    src[(y1 * sw + x0) * 4 + c] * (1 - wx) * wy +
                    src[(y1 * sw + x1) * 4 + c] * wx       * wy;
                dst[(y * dw + x) * 4 + c] = (unsigned char)(v + 0.5f);
            }
        }
    }
}

std::string Hex2(int v) {
    char b[16];
    snprintf(b, sizeof(b), "%02X", v & 0xFF);
    return b;
}

std::string JsonEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else o += c;
    }
    return o;
}

} // namespace

bool BuildPack(const std::vector<std::string>& imagePaths,
               const std::string& packName,
               const std::string& outDir,
               int cellPx,
               PackResult& out,
               std::string& err) {
    out = PackResult();
    out.cellPx = cellPx;
    if (imagePaths.size() < 2) { err = "at least 2 images required"; return false; }
    if (cellPx < 8 || cellPx > 128) { err = "cell size out of range"; return false; }

    int pagePx = cellPx * 16;          // 16x16 cells per page
    int perPage = 256;

    MakeDir(outDir);
    std::string fontDir = outDir + "/font";
    MakeDir(fontDir);

    // load + resize all images
    std::vector<Img> cells;
    cells.reserve(imagePaths.size());
    for (const auto& p : imagePaths) {
        int w = 0, h = 0, n = 0;
        unsigned char* data = stbi_load(p.c_str(), &w, &h, &n, 4);
        if (!data) {
            out.warnings.push_back("cannot read: " + p);
            continue;
        }
        Img im;
        im.w = cellPx; im.h = cellPx;
        im.px.resize((size_t)cellPx * cellPx * 4);
        ResizeRGBA(data, w, h, im.px.data(), cellPx, cellPx);
        stbi_image_free(data);
        cells.push_back(std::move(im));
    }
    if (cells.size() < 2) { err = "need at least 2 readable images"; return false; }

    int totalPages = (int)((cells.size() + perPage - 1) / perPage);

    // one RGBA page buffer reused
    std::vector<unsigned char> page((size_t)pagePx * pagePx * 4, 0);

    for (int pg = 0; pg < totalPages; ++pg) {
        std::fill(page.begin(), page.end(), 0);
        for (int i = 0; i < perPage; ++i) {
            int idx = pg * perPage + i;
            if (idx >= (int)cells.size()) break;
            int cx = (i % 16) * cellPx;
            int cy = (i / 16) * cellPx;
            const Img& im = cells[idx];
            for (int y = 0; y < cellPx; ++y) {
                memcpy(&page[((size_t)(cy + y) * pagePx + cx) * 4],
                       &im.px[(size_t)y * cellPx * 4],
                       (size_t)cellPx * 4);
            }
        }
        int pageCode = 0xE0 + pg;
        std::string fn = fontDir + "/glyph_" + Hex2(pageCode) + ".png";
        if (!stbi_write_png(fn.c_str(), pagePx, pagePx, 4, page.data(), pagePx * 4)) {
            err = "failed writing " + fn;
            return false;
        }
        out.writtenFiles.push_back(fn);
    }

    out.pages = totalPages;
    out.count = (int)cells.size();
    out.startCharHex = "E000";

    // ---- config json (the thing user copies with Ctrl+A / Ctrl+C) ----
    std::ostringstream js;
    js << "{\n";
    js << "  \"packName\": \"" << JsonEscape(packName) << "\",\n";
    js << "  \"cellPx\": " << cellPx << ",\n";
    js << "  \"pagePx\": " << pagePx << ",\n";
    js << "  \"glyphPages\": [";
    for (int i = 0; i < totalPages; ++i) {
        if (i) js << ", ";
        js << "\"glyph_" << Hex2(0xE0 + i) << ".png\"";
    }
    js << "],\n";
    js << "  \"count\": " << cells.size() << ",\n";
    js << "  \"puaStart\": \"U+E000\",\n";
    js << "  \"mapping\": [\n";
    for (size_t i = 0; i < cells.size(); ++i) {
        int cp = 0xE000 + (int)i;
        char buf[64];
        snprintf(buf, sizeof(buf),
                 "    {\"index\": %d, \"char\": \"\\u%04X\", \"row\": %d, \"col\": %d}",
                 (int)i, cp, (int)(i % 256) / 16, (int)(i % 256) % 16);
        js << buf;
        if (i + 1 < cells.size()) js << ",";
        js << "\n";
    }
    js << "  ]\n";
    js << "}\n";
    out.configJson = js.str();

    // write config next to pack
    std::string cfgPath = outDir + "/emoji_custom_config.json";
    FILE* f = fopen(cfgPath.c_str(), "wb");
    if (f) {
        fwrite(out.configJson.data(), 1, out.configJson.size(), f);
        fclose(f);
        out.writtenFiles.push_back(cfgPath);
    }
    return true;
}
