#include "filedialog.h"
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>

std::vector<std::string> PickImages() {
    std::vector<std::string> out;
    wchar_t buf[8192] = {0};
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg)\0*.png;*.jpg;*.jpeg\0All files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = sizeof(buf) / sizeof(wchar_t);
    ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return out;

    wchar_t* dir = buf;
    size_t dirLen = wcslen(dir);
    wchar_t* p = buf + dirLen + 1;
    if (*p == 0) {
        // single selection: whole buffer is a path
        char a[8192]; WideCharToMultiByte(CP_ACP, 0, buf, -1, a, sizeof(a), 0, 0);
        out.push_back(a);
    } else {
        while (*p) {
            std::wstring full = std::wstring(dir) + L"\\" + p;
            char a[8192]; WideCharToMultiByte(CP_ACP, 0, full.c_str(), -1, a, sizeof(a), 0, 0);
            out.push_back(a);
            p += wcslen(p) + 1;
        }
    }
    return out;
}

std::string PickFolder() {
    char buf[1024] = {0};
    wchar_t w[1024] = {0};
    BROWSEINFOW bi;
    memset(&bi, 0, sizeof(bi));
    bi.lpszTitle = L"Select output folder";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return "";
    SHGetPathFromIDListW(pidl, w);
    WideCharToMultiByte(CP_ACP, 0, w, -1, buf, sizeof(buf), 0, 0);
    return buf;
}

#elif defined(__ANDROID__)

#include <vector>
#include <string>
std::vector<std::string> AndroidPickImages();

std::vector<std::string> PickImages() { return AndroidPickImages(); }
std::string PickFolder() { return ""; }

#else

#include <cstdio>
#include <cstdlib>
#include <iostream>

static std::vector<std::string> Split(const std::string& s, char sep) {
    std::vector<std::string> r; std::string cur;
    for (char c : s) { if (c == sep) { if (!cur.empty()) r.push_back(cur); cur.clear(); } else cur += c; }
    if (!cur.empty()) r.push_back(cur);
    return r;
}

std::vector<std::string> PickImages() {
    std::vector<std::string> out;
#ifdef __APPLE__
    FILE* f = popen("osascript -e 'POSIX path of (choose file with prompt \"Select images\" of type {\"public.png\",\"public.jpeg\",\"jpg\"} with multiple selections allowed)' 2>/dev/null", "r");
    if (!f) return out;
    std::string all; char line[1024];
    while (fgets(line, sizeof(line), f)) all += line;
    pclose(f);
    return Split(all, '\n');
#else
    FILE* f = popen("zenity --file-selection --multiple --separator=$'\\n' --title='Select images' --file-filter='Images | *.png *.jpg *.jpeg' 2>/dev/null", "r");
    if (!f) {
        f = popen("kdialog --getopenfilename . '*.png *.jpg *.jpeg' --multiple --separate-output 2>/dev/null", "r");
        if (!f) return out;
    }
    std::string all; char line[1024];
    while (fgets(line, sizeof(line), f)) all += line;
    pclose(f);
    return Split(all, '\n');
#endif
}

std::string PickFolder() {
#ifdef __APPLE__
    FILE* f = popen("osascript -e 'POSIX path of (choose folder with prompt \"Output folder\")' 2>/dev/null", "r");
    if (!f) return "";
    std::string s; char line[1024];
    while (fgets(line, sizeof(line), f)) s += line;
    pclose(f);
    if (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
#else
    FILE* f = popen("zenity --file-selection --directory --title='Output folder' 2>/dev/null", "r");
    if (!f) { f = popen("kdialog --getexistingdirectory . 2>/dev/null", "r"); if (!f) return ""; }
    std::string s; char line[1024];
    while (fgets(line, sizeof(line), f)) s += line;
    pclose(f);
    if (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
#endif
}
#endif
