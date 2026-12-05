#include <SDL.h>
#include <SDL_opengl.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include "packer.h"
#include "filedialog.h"
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static ImFont* g_font = nullptr;

static void LoadChineseFont(float sizePx) {
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    const char* candidates[] = {
#ifdef _WIN32
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyhbd.ttc",
        "C:/Windows/Fonts/simhei.ttf",
#elif __APPLE__
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/STHeiti Light.ttc",
#elif defined(__ANDROID__)
        "/system/fonts/NotoSansCJK-Regular.ttc",
        "/system/fonts/NotoSansCJK.ttc",
        "/system/fonts/DroidSansFallback.ttf",
        "/system/fonts/NotoSansSC-Regular.otf",
#else
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/usr/share/fonts/truetype/arphic/uming.ttc",
#endif
        nullptr
    };
    for (int i = 0; candidates[i]; ++i) {
        if (FILE* f = fopen(candidates[i], "rb")) {
            fclose(f);
            g_font = ImGui::GetIO().Fonts->AddFontFromFileTTF(
                candidates[i], sizePx, &cfg, ImGui::GetIO().Fonts->GetGlyphRangesChineseFull());
            if (g_font) return;
        }
    }
}

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
#ifdef __ANDROID__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

#ifdef __ANDROID__
    SDL_WindowFlags flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    SDL_Window* win = SDL_CreateWindow("Universal Emoji 表情包生成器",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 0, 0, flags);
#else
    SDL_WindowFlags flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_Window* win = SDL_CreateWindow("Universal Emoji 表情包生成器",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 980, 720, flags);
#endif
    if (!win) return 1;
    SDL_GLContext gl = SDL_GL_CreateContext(win);
    SDL_GL_MakeCurrent(win, gl);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(win, gl);
#ifdef __ANDROID__
    ImGui_ImplOpenGL3_Init("#version 300 es");
#else
    ImGui_ImplOpenGL3_Init("#version 130");
#endif
    LoadChineseFont(19.0f);
    if (!g_font) g_font = io.Fonts->AddFontDefault();

    std::vector<std::string> images;
    char nameBuf[128] = "我的自定义表情";
#ifdef __ANDROID__
    std::string outDir = std::string(SDL_AndroidGetExternalStoragePath() ? SDL_AndroidGetExternalStoragePath() : ".") + "/output";
#else
    std::string outDir = "./output";
#endif
    int cellPx = 32;
    PackResult result;
    std::string status;
    std::string err;
    bool running = true;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ImGui_ImplSDL2_ProcessEvent(&e);
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE &&
                e.window.windowID == SDL_GetWindowID(win)) running = false;
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        ImGui::PushFont(g_font);

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##main", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

        ImGui::Text("Universal Emoji — 基岩版自定义表情包生成器");
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::SetNextItemWidth(340);
        ImGui::InputText("表情包名称", nameBuf, sizeof(nameBuf));

        ImGui::SetNextItemWidth(340);
        {
            static char dirBuf[512] = "./output";
            snprintf(dirBuf, sizeof(dirBuf), "%s", outDir.c_str());
            ImGui::InputText("输出目录", dirBuf, sizeof(dirBuf), ImGuiInputTextFlags_ReadOnly);
        }
        ImGui::SameLine();
        if (ImGui::Button("选择目录")) {
            std::string d = PickFolder();
            if (!d.empty()) outDir = d;
        }

        ImGui::Spacing();
        ImGui::Text("格子尺寸：");
        ImGui::SameLine();
        ImGui::RadioButton("高清 32px（512x512 每页）", &cellPx, 32);
        ImGui::SameLine();
        ImGui::RadioButton("轻量 16px（256x256 每页）", &cellPx, 16);

        ImGui::Spacing();
        if (ImGui::Button("添加图片（可多选，至少 2 张）", ImVec2(240, 32))) {
            std::vector<std::string> picked = PickImages();
            for (auto& p : picked) images.push_back(p);
        }
        ImGui::SameLine();
        if (ImGui::Button("清空", ImVec2(80, 32))) { images.clear(); result = PackResult(); status.clear(); err.clear(); }
        ImGui::SameLine();
        ImGui::TextColored(images.size() >= 2 ? ImVec4(0.4f, 0.9f, 0.5f, 1.0f) : ImVec4(1, 0.5f, 0.4f, 1),
            "已选 %d 张%s", (int)images.size(), images.size() >= 2 ? "" : "（还差 1 张）");

        ImGui::BeginChild("list", ImVec2(0, 130), true);
        for (size_t i = 0; i < images.size(); ++i) {
            ImGui::Text("%02d  %s", (int)i + 1, images[i].c_str());
        }
        if (images.empty()) ImGui::TextDisabled("还没有图片");
        ImGui::EndChild();

        ImGui::Spacing();
        bool canBuild = images.size() >= 2 && nameBuf[0];
        if (!canBuild) ImGui::BeginDisabled();
        if (ImGui::Button("生成资源包", ImVec2(160, 36))) {
            err.clear();
            std::string dir = outDir;
            if (BuildPack(images, nameBuf, dir, cellPx, result, err)) {
                char b[256];
                snprintf(b, sizeof(b), "生成成功：%d 个字形 / %d 页，文件在 %s",
                         result.count, result.pages, dir.c_str());
                status = b;
            } else {
                status = "生成失败：" + err;
            }
        }
        if (!canBuild) ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("复制配置到剪贴板", ImVec2(180, 36)) && !result.configJson.empty()) {
            ImGui::SetClipboardText(result.configJson.c_str());
            status = "配置已复制到剪贴板，直接 Ctrl+V 粘贴";
        }

        if (!status.empty()) ImGui::TextWrapped("%s", status.c_str());
        if (!result.warnings.empty()) {
            ImGui::TextColored(ImVec4(1, 0.7f, 0.3f, 1), "跳过 %d 个读不了的文件", (int)result.warnings.size());
        }

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1, 0.85f, 0.4f, 1),
            "用法：点下面的文本框 → Ctrl+A 全选 → Ctrl+C 复制 → 粘贴到 emoji_custom_config.json");
        ImGui::BeginChild("cfg", ImVec2(0, 0), true);
        static char cfgBuf[65536];
        size_t len = result.configJson.size();
        if (len >= sizeof(cfgBuf)) len = sizeof(cfgBuf) - 1;
        memcpy(cfgBuf, result.configJson.c_str(), len);
        cfgBuf[len] = 0;
        ImGui::InputTextMultiline("##cfg", cfgBuf, sizeof(cfgBuf), ImVec2(-1, -1),
            ImGuiInputTextFlags_ReadOnly);
        ImGui::EndChild();

        ImGui::End();
        ImGui::PopFont();

        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.09f, 0.10f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(win);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
