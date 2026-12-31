#pragma once

// What the Hailstone build exports: included at the end of MQ2AutoSize.cpp, after the plugin's own callbacks.

#undef OnEndZone
#undef OnPulse
#undef InitializePlugin
#undef ShutdownPlugin
#undef OnLoadPlugin
#undef OnUnloadPlugin

namespace mqcompat {

inline void FindConfigFolder() {
    char folder[MAX_PATH * 3] = {0};
    wchar_t wide[MAX_PATH] = {0};
    host->config_dir(host->host, folder, sizeof folder);
    // The client gives UTF-8, the profile functions take the ANSI code page.
    MultiByteToWideChar(CP_UTF8, 0, folder, -1, wide, MAX_PATH);
    WideCharToMultiByte(CP_ACP, 0, wide, -1, gPathConfig, MAX_PATH, nullptr, nullptr);
    snprintf(INIFileName, sizeof INIFileName, "%s\\MQ2AutoSize.ini", gPathConfig);
}

inline void Pulse() {
    static ULONGLONG next_look = 0;
    static bool in_game = false; // as the plugin was told
    const ULONGLONG now = GetTickCount64();
    if (now < next_look) return;
    next_look = now + 50;

    Refresh();
    // MacroQuest's OnLoadPlugin and OnUnloadPlugin, for the two plugins the "Synchronize clients" part uses.
    static ULONGLONG next_plugins = 0;
    if (now >= next_plugins) {
        next_plugins = now + 1000;
        const std::pair<const char*, const bool*> others[] = {{"MQ2DanNet", &loadedDannet}, {"MQ2EQBC", &loadedEQBC}};
        for (const auto& [name, loaded] : others)
            if (const bool is = IsPluginLoaded(name); is != *loaded) is ? AutoSize_OnLoadPlugin(name) : AutoSize_OnUnloadPlugin(name);
    }
    // Told from here, not from the client's SetGameState: that comes only on a change, so not to a plugin loaded in a
    // zone, and before the character is known.
    if (const bool known = pLocalPC != nullptr; known != in_game) {
        in_game = known;
        if (!known) gGameState = GAMESTATE_CHARSELECT; // the next character's settings are read
    }
    if (!in_game || !pLocalPlayer) return;
    ExplainIfUnable();
    AutoSize_OnPulse();
}

inline void DrawPanel() {
    if (!panel || !panel_open || !pLocalPC) return;
    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(host->imgui_context(host->host)));
    if (!ImGui::GetCurrentContext()) return;
    ImGui::SetNextWindowSize(ImVec2(460, 0), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("MQ2AutoSize", &panel_open)) panel();
    ImGui::End();
}

} // namespace mqcompat

HAILSTONE_API void InitializePlugin(void) {
    mqcompat::Guarded("InitializePlugin", [] {
        mqcompat::FindConfigFolder();
        AutoSize_InitializePlugin();
    });
}

HAILSTONE_API void ShutdownPlugin(void) {
    mqcompat::Guarded("ShutdownPlugin", [] {
        AutoSize_ShutdownPlugin();
    });
}

HAILSTONE_API void OnPulse(void) {
    mqcompat::Guarded("OnPulse", [] { mqcompat::Pulse(); });
}

HAILSTONE_API void OnUpdateImGui(void) {
    mqcompat::Guarded("OnUpdateImGui", [] { mqcompat::DrawPanel(); });
}

HAILSTONE_API void OnEndZone(void) {
    mqcompat::Guarded("OnEndZone", [] {
        mqcompat::Refresh();
        AutoSize_OnEndZone();
    });
}
