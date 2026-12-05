#pragma once
#include <string>
#include <vector>

struct PackResult {
    int              count = 0;
    int              pages = 0;
    int              cellPx = 0;
    std::string      startCharHex;   // e.g. "E000"
    std::string      configJson;     // full json text for copy/paste
    std::vector<std::string> writtenFiles;
    std::vector<std::string> warnings;
};

// Build a Bedrock glyph resource pack from >=2 images.
// cellPx: glyph cell size in px (32 = HD 512x512 page, 16 = lite 256x256 page)
bool BuildPack(const std::vector<std::string>& imagePaths,
               const std::string& packName,
               const std::string& outDir,
               int cellPx,
               PackResult& out,
               std::string& err);
