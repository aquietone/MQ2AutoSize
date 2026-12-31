#pragma once

// The part of MacroQuest's plugin API that MQ2AutoSize uses, over Hailstone's plugin SDK, so that MQ2AutoSize.cpp builds for
// both. Include it where the MacroQuest build includes <mq/Plugin.h>, in that one source file only.
//
// The game is read through the host table and TLOs (ParseMacroData), not through the game's memory. The
// structs below hold what those give, as of the last Refresh. Everything here runs on the client's thread.

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <format>
#include <list>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <windows.h>

#ifdef MQCOMPAT_IMGUI // the plugin draws: CMakeLists.txt sets it
#include "imgui.h"
#define MQCOMPAT_PLUGIN HAILSTONE_PLUGIN HAILSTONE_PLUGIN_IMGUI
#else
#define MQCOMPAT_PLUGIN HAILSTONE_PLUGIN
#endif

#include "hailstone_plugin.h"

constexpr size_t MAX_STRING = 2048;

#define PLUGIN_API static
#define PLUGIN_VERSION(version) static const float MQ2Version = static_cast<float>(version)
#define PreSetup(name) MQCOMPAT_PLUGIN static_assert(true)

// Exports.h exports these under their real names.
#define OnEndZone AutoSize_OnEndZone
#define OnPulse AutoSize_OnPulse
#define InitializePlugin AutoSize_InitializePlugin
#define ShutdownPlugin AutoSize_ShutdownPlugin
#define OnLoadPlugin AutoSize_OnLoadPlugin
#define OnUnloadPlugin AutoSize_OnUnloadPlugin

namespace fmt = std; // enough for fmt::format

// ---- strings

namespace mqcompat {

// The CRT's strcpy_s, strcat_s and sprintf_s end the process when the text does not fit. These cut it.
inline void CopyString(char* out, size_t size, const char* text) {
    if (!out || size == 0) return;
    size_t length = text ? strnlen(text, size - 1) : 0;
    if (length) memmove(out, text, length);
    out[length] = '\0';
}
template <size_t N> void CopyString(char (&out)[N], const char* text) { CopyString(out, N, text); }

template <size_t N> int FormatString(char (&out)[N], const char* format, ...) {
    va_list args;
    va_start(args, format);
    int length = vsnprintf(out, N, format, args);
    va_end(args);
    return length;
}
template <size_t N> int FormatList(char (&out)[N], const char* format, va_list args) {
    return vsnprintf(out, N, format, args);
}
template <size_t N> void AppendString(char (&out)[N], const char* text) {
    const size_t length = strnlen(out, N - 1);
    CopyString(out + length, N - length, text);
}

// ${expression}, or "" when it has no value.
inline std::string Read(const std::string& expression) {
    char out[MAX_STRING] = {0};
    if (::ParseMacroData(("${" + expression + "}").c_str(), out, sizeof out) < 0) return {};
    return strcmp(out, "NULL") == 0 ? std::string() : std::string(out);
}
inline bool ReadBool(const std::string& expression) { return Read(expression) == "TRUE"; }

} // namespace mqcompat

#define strcpy_s mqcompat::CopyString
#define strcat_s mqcompat::AppendString
#define sprintf_s mqcompat::FormatString
#define vsprintf_s mqcompat::FormatList

// MacroQuest's: the text is replaced by what it reads.
inline bool ParseMacroData(char* text, size_t size) {
    char out[MAX_STRING] = {0};
    const bool read = ::ParseMacroData(text, out, sizeof out) >= 0;
    mqcompat::CopyString(text, size, read ? out : "NULL");
    return read;
}

inline void DebugSpewAlways(const char*, ...) {}

inline bool ci_equals(std::string_view a, std::string_view b) {
    return a.size() == b.size() && _strnicmp(a.data(), b.data(), a.size()) == 0;
}
inline int GetIntFromString(const char* text, int otherwise) {
    if (!text) return otherwise;
    char* end = nullptr;
    long value = strtol(text, &end, 10);
    return end == text ? otherwise : static_cast<int>(value);
}

inline bool GetBoolFromString(const char* text, bool otherwise) {
    for (const char* yes : {"true", "on", "yes", "1"})
        if (!_stricmp(text, yes)) return true;
    for (const char* no : {"false", "off", "no", "0"})
        if (!_stricmp(text, no)) return false;
    return otherwise;
}

namespace mqcompat {
inline const char* SkipSpaces(const char* line) {
    while (*line == ' ' || *line == '\t') ++line;
    return line;
}
inline const char* SkipArg(const char* line) {
    for (bool quoted = false; *line && (quoted || (*line != ' ' && *line != '\t')); ++line)
        if (*line == '"') quoted = !quoted;
    return line;
}
} // namespace mqcompat

// The line after its first `count` arguments.
inline const char* GetNextArg(const char* line, int count = 1) {
    line = mqcompat::SkipSpaces(line);
    while (count-- > 0) line = mqcompat::SkipSpaces(mqcompat::SkipArg(line));
    return line;
}

// The n-th argument (from 1). Spaces separate, a "quoted run" is one argument. `out` holds MAX_STRING.
inline void GetArg(char* out, const char* line, int number, bool leave_quotes = false) {
    const char* text = GetNextArg(line, number - 1);
    const char* end = mqcompat::SkipArg(text);
    size_t length = 0;
    for (; text < end && length < MAX_STRING - 1; ++text)
        if (leave_quotes || *text != '"') out[length++] = *text;
    out[length] = '\0';
}

// ---- settings

inline char INIFileName[MAX_PATH] = {0}; // Exports.h: <the plugin's folder>\\MQ2AutoSize.ini
inline char gPathConfig[MAX_PATH] = {0};
namespace mqplugin { inline constexpr const char* PluginName = "MQ2AutoSize"; }

#undef GetPrivateProfileString
#undef GetPrivateProfileInt
#undef WritePrivateProfileString

inline void GetPrivateProfileString(const std::string& section, const std::string& key, const std::string& otherwise,
                                    char* out, size_t size, const char* file) {
    GetPrivateProfileStringA(section.c_str(), key.c_str(), otherwise.c_str(), out, static_cast<DWORD>(size), file);
}
inline int GetPrivateProfileInt(const char* section, const char* key, int otherwise, const char* file) {
    return static_cast<int>(GetPrivateProfileIntA(section, key, otherwise, file));
}
inline bool GetPrivateProfileBool(const char* section, const char* key, bool otherwise, const char* file) {
    char text[32] = {0};
    GetPrivateProfileStringA(section, key, "", text, sizeof text, file);
    return GetBoolFromString(text, otherwise);
}
inline void WritePrivateProfileString(const std::string& section, const std::string& key, const std::string& text,
                                      const char* file) {
    WritePrivateProfileStringA(section.c_str(), key.c_str(), text.c_str(), file);
}
#ifdef MQCOMPAT_IMGUI
// ---- the settings window: MacroQuest shows a plugin's panel in its own settings, here it has a window

namespace mqcompat {
using PanelFn = void (*)();
inline PanelFn panel = nullptr;
inline bool panel_open = false;
} // namespace mqcompat

inline void AddSettingsPanel(const char*, mqcompat::PanelFn draw) { mqcompat::panel = draw; }
inline void RemoveSettingsPanel(const char*) { mqcompat::panel = nullptr; }

#endif

// ---- spawns

enum eSpawnType { NONE, PC, NPC, PET, MERCENARY, MOUNT, CORPSE, FLYER };

class PlayerClient {
public:
    uint32_t SpawnID = 0;
    float X = 0.0f, Y = 0.0f;
    eSpawnType Type = NONE;
    uint64_t Incarnation = 0; // Hailstone's: tells a spawn from a later one with its id
    uint32_t MountID = 0;     // what it rides, 0 none
    PlayerClient* Next = nullptr;
    PlayerClient* GetNext() const { return Next; }
};

inline eSpawnType GetSpawnType(const PlayerClient* spawn) { return spawn ? spawn->Type : NONE; }
inline float GetDistance2D(const PlayerClient* a, const PlayerClient* b) { return std::hypot(a->X - b->X, a->Y - b->Y); }

struct PcClient {
    bool Group = false;
};
struct RaidInfo {
    int RaidMemberCount = 0; // only whether there is a raid
};

inline PlayerClient* pLocalPlayer = nullptr; // null while zoning
inline PcClient* pLocalPC = nullptr;         // null until a character is in the world
inline RaidInfo raid_info;
inline RaidInfo* const pRaid = &raid_info;
inline int gGameState = 0;
inline int GetGameState() { return gGameState; }

namespace mqcompat {

inline PlayerClient player;
inline PcClient character;

inline bool Fill(const HailstoneSpawn& from, PlayerClient& to) {
    to = {};
    to.SpawnID = from.id;
    to.X = from.x;
    to.Y = from.y;
    to.Incarnation = from.incarnation;
    // As MacroQuest's GetSpawnType. Its name test also takes a mount whose rider is not known.
    const std::string_view name(from.name, strnlen(from.name, sizeof from.name));
    if (from.is_corpse) to.Type = CORPSE;
    else if (!from.is_npc) to.Type = PC;
    else if (from.rider_id || name.find("`s_Mount") != std::string_view::npos) to.Type = MOUNT;
    else if (from.owner_id) to.Type = PET;
    else if (from.is_mercenary) to.Type = MERCENARY;
    else if (std::isnan(from.x) && std::isnan(from.y) && std::isnan(from.z)) to.Type = FLYER;
    else to.Type = NPC;
    return true;
}

// The zone's spawns, read again each time the plugin takes the head of the list. Not kept past the current callback.
struct SpawnList {
    operator PlayerClient*() const {
        static std::vector<PlayerClient> spawns;
        static std::vector<std::pair<uint32_t, uint32_t>> riders; // rider, mount
        spawns.clear();
        riders.clear();
        HailstoneSpawn row{};
        row.size = sizeof row;
        for (uint32_t after = 0; host->next_spawn(host->host, after, &row); after = row.id, row.size = sizeof row) {
            Fill(row, spawns.emplace_back());
            if (row.rider_id) riders.emplace_back(row.rider_id, row.id);
        }
        // Mounts last: one that is sized both for its rider and as a mount ends up with its own size.
        std::ranges::stable_partition(spawns, [](const PlayerClient& spawn) { return spawn.Type != MOUNT; });
        for (size_t i = 0; i + 1 < spawns.size(); ++i) spawns[i].Next = &spawns[i + 1];
        for (const auto& [rider, mount] : riders)
            for (PlayerClient& spawn : spawns)
                if (spawn.SpawnID == rider) spawn.MountID = mount;
        return spawns.empty() ? nullptr : spawns.data();
    }
};

inline void Refresh() {
    HailstonePlayer now{};
    now.size = sizeof now;
    if (!host || !host->get_player(host->host, &now)) now = {};
    gGameState = now.game_state;
    pLocalPlayer = nullptr;
    raid_info.RaidMemberCount = now.in_raid ? 1 : 0;
    character.Group = now.in_group != 0;
    if (now.game_state != GAMESTATE_INGAME) {
        pLocalPC = nullptr;
        return;
    }
    HailstoneSpawn self{};
    self.size = sizeof self;
    if (!now.in_zone || !now.spawn_id || !host->get_spawn(host->host, now.spawn_id, &self)) return;
    Fill(self, player);
    pLocalPlayer = &player;
    pLocalPC = &character;
}

// ---- the drawn size: the client's spawn_visuals service

inline const HailstoneSpawnVisualsV1* Visuals() {
    static const HailstoneSpawnVisualsV1* const service = [] {
        const void* table = HAILSTONE_HOST_HAS(host, get_service)
                                ? host->get_service(host->host, HAILSTONE_SERVICE_SPAWN_VISUALS, 1) : nullptr;
        return static_cast<const HailstoneSpawnVisualsV1*>(table);
    }();
    return service;
}

constexpr uint32_t kDrawCaps = HAILSTONE_CAP_READ | HAILSTONE_CAP_UI | HAILSTONE_CAP_EXTEND;

// Says once why nothing will change size, when that is so.
inline void ExplainIfUnable() {
    static bool said = false;
    if (said) return;
    if (!Visuals()) WriteChatf("\ayMQ2AutoSize\aw:: \arThis Hailstone cannot resize spawns: a newer version is needed.");
    else if ((host->caps(host->host) & kDrawCaps) != kDrawCaps)
        WriteChatf("\ayMQ2AutoSize\aw:: \arThis server's rules do not let plugins resize spawns (needs read, ui and extend).");
    else return;
    said = true;
}

// ChangeHeight on this screen only. 0 gives the spawn its own size back. A rider is drawn at its mount's scale, so its
// mount goes with it, as ChangeHeight's does.
inline void SetDrawnSize(const PlayerClient& spawn, float size) {
    const HailstoneSpawnVisualsV1* visuals = Visuals();
    if (!visuals) return;
    visuals->set_size(host->host, spawn.SpawnID, spawn.Incarnation, size);
    HailstoneSpawn mount{};
    mount.size = sizeof mount;
    if (spawn.MountID) {
        if (host->get_spawn(host->host, spawn.MountID, &mount))
            visuals->set_size(host->host, mount.id, mount.incarnation, size);
        return;
    }
    if (&spawn != &player) return;
    // pLocalPlayer is not read from the spawn list, so what it rides is not known yet.
    for (uint32_t after = 0; host->next_spawn(host->host, after, &mount); after = mount.id, mount.size = sizeof mount)
        if (mount.rider_id == player.SpawnID) {
            visuals->set_size(host->host, mount.id, mount.incarnation, size);
            return;
        }
}

} // namespace mqcompat

inline const mqcompat::SpawnList pSpawnList;

// There is no ChangeHeight to detour here: the plugin's own call of it, through its trampoline, sets the drawn size.
#define DETOUR_TRAMPOLINE_DEF(result, name, parameters)                                                                \
    result name(float size, float, float, bool) { mqcompat::SetDrawnSize(*reinterpret_cast<PlayerClient*>(this), size); }
#define EzDetour(address, detour, trampoline) ((void)0)
#define RemoveDetour(address) ((void)0)

inline bool IsPluginLoaded(const char* name) {
    // The host table does not list plugins: a command only that one adds tells.
    const char* command = ci_equals(name, "MQ2DanNet") ? "/dgexecute" : "/bccmd";
    return HAILSTONE_HOST_HAS(host, command_exists) &&
           host->command_exists(host->host, command) == HAILSTONE_COMMAND_ADDED;
}

// ---- commands

namespace mqcompat {
// Commands Hailstone lacks or spells otherwise are changed here.
inline void RunOne(std::string line) {
    if (!_strnicmp(line.c_str(), "/mqsettings ", 12)) { // the plugin's panel has a window of its own here
        panel_open = !panel_open;
        return;
    }
    DoCommand(line.c_str());
}
} // namespace mqcompat

// Runs at once. Hailstone has no /multiline: its commands are run one by one. One sent to other characters
// ("/squelch /dgge /multiline ; a; b", EQBC's "/bcg //multiline ; ...") is sent to them one by one.
inline void HideDoCommand(PlayerClient*, const char* text, bool) {
    constexpr std::string_view kMultiline = "/multiline ;";
    std::string line = text;
    const size_t at = line.find(kMultiline);
    if (at == std::string::npos) return mqcompat::RunOne(line);
    const std::string before = line.substr(0, at);
    line.erase(0, at + kMultiline.size());
    while (!line.empty()) {
        const size_t end = line.find(';');
        std::string one = line.substr(0, end);
        line.erase(0, end == std::string::npos ? line.size() : end + 1);
        one.erase(0, one.find_first_not_of(' '));
        one.erase(one.find_last_not_of(' ') + 1);
        if (!one.empty()) mqcompat::RunOne(before + one);
    }
}

inline void RunMQCommand(const char* text) { HideDoCommand(nullptr, text, false); }
inline void RunMQCommandf(const char* format, ...) {
    char line[MAX_STRING];
    va_list args;
    va_start(args, format);
    mqcompat::FormatList(line, format, args);
    va_end(args);
    RunMQCommand(line);
}
#define DoCommand RunMQCommand
#define DoCommandf RunMQCommandf

using MQCommandFn = void (*)(PlayerClient*, const char*);

namespace mqcompat {

// Nothing may be thrown into the client.
template <typename Fn> void Guarded(const char* what, Fn fn) noexcept {
    try {
        fn();
    } catch (const std::exception& e) {
        if (host) host->log(host->host, 2, (std::string("MQ2AutoSize: ") + what + " failed: " + e.what()).c_str());
    }
}

template <typename Function> void CommandTrampoline(void* user, const char* args) noexcept {
    Guarded("a command", [&] {
        Refresh();
        if (!pLocalPC) return;
        char line[MAX_STRING];
        CopyString(line, args);
        reinterpret_cast<Function>(user)(pLocalPlayer, line);
    });
}

template <typename Function> void Add(const char* name, Function fn) {
    if (!::AddCommand(name, &CommandTrampoline<Function>, reinterpret_cast<void*>(fn)))
        WriteChatf("\arMQ2AutoSize: Could not add the command %s", name);
}

} // namespace mqcompat

inline void AddCommand(const char* name, MQCommandFn fn, bool = false, bool = true, bool = false) { mqcompat::Add(name, fn); }

// ---- the TLO

struct MQVarPtr {
    uint64_t UInt64 = 0;
};

class MQ2Type;
struct MQTypeVar {
    MQ2Type* Type = nullptr;
    union {
        uint32_t DWord;
        int32_t Int;
        float Float;
        void* Ptr;
        uint64_t UInt64 = 0;
    };
    void Set(int value) { Int = value; }
    void Set(bool value) { Int = value ? 1 : 0; }
    void Set(float value) { Float = value; }
};

struct MQTypeMember {
    int ID;
    std::string Name;
};

class MQ2Type {
public:
    explicit MQ2Type(const char*) {}
    virtual ~MQ2Type() = default;
    virtual bool GetMember(MQVarPtr, const char*, char*, MQTypeVar&) { return false; }
    virtual bool ToString(MQVarPtr, char*) { return false; } // writes up to MAX_STRING
    MQTypeMember* FindMember(const char* name) {
        for (MQTypeMember& member : members_)
            if (!_stricmp(member.Name.c_str(), name)) return &member;
        return nullptr;
    }

protected:
    void AddMember(int id, const char* name) { members_.push_back({id, name}); }

private:
    std::list<MQTypeMember> members_;
};
#define ScopedTypeMember(scope, name) AddMember(static_cast<int>(scope::name), #name)

namespace mqcompat {
inline MQ2Type int_type{"int"}, string_type{"string"}, float_type{"float"}, bool_type{"bool"};
}
namespace mq::datatypes {
inline MQ2Type* const pIntType = &mqcompat::int_type;
inline MQ2Type* const pStringType = &mqcompat::string_type;
inline MQ2Type* const pFloatType = &mqcompat::float_type;
inline MQ2Type* const pBoolType = &mqcompat::bool_type;
} // namespace mq::datatypes
namespace datatypes = mq::datatypes;

inline char DataTypeTemp[MAX_STRING] = {0};

using MQDataFn = bool (*)(const char* index, MQTypeVar& out);

namespace mqcompat {
inline int DataTrampoline(void* user, const char* index, const char* member, const char*, HailstoneValue* out) noexcept {
    int answered = 0;
    Guarded("a TLO", [&] {
        static char text[MAX_STRING]; // the client copies it when this returns
        MQTypeVar self, value;
        if (!reinterpret_cast<MQDataFn>(user)(index ? index : "", self) || !self.Type) return;
        if (!member) { // the object by itself: ToString's text, TRUE and FALSE as a bool
            if (!self.Type->ToString({self.UInt64}, text)) return;
            if (!strcmp(text, "TRUE") || !strcmp(text, "FALSE")) *out = {HAILSTONE_BOOL, text[0] == 'T' ? 1 : 0, 0.0, nullptr};
            else *out = {HAILSTONE_STRING, 0, 0.0, text};
            answered = 1;
            return;
        }
        char no_index[1] = {0};
        if (!self.Type->GetMember({self.UInt64}, member, no_index, value)) return;
        if (value.Type == &bool_type) *out = {HAILSTONE_BOOL, value.Int ? 1 : 0, 0.0, nullptr};
        else if (value.Type == &int_type) *out = {HAILSTONE_INT, value.Int, 0.0, nullptr};
        else if (value.Type == &float_type) *out = {HAILSTONE_FLOAT, 0, value.Float, nullptr};
        else if (value.Type == &string_type) {
            CopyString(text, static_cast<const char*>(value.Ptr));
            *out = {HAILSTONE_STRING, 0, 0.0, text};
        } else return;
        answered = 1;
    });
    return answered;
}
} // namespace mqcompat

inline void AddMQ2Data(const char* name, MQDataFn fn) {
    if (!::AddTopLevelObject(name, &mqcompat::DataTrampoline, reinterpret_cast<void*>(fn)))
        WriteChatf("\arMQ2AutoSize: Could not add the TLO %s", name);
}
inline void RemoveMQ2Data(const char* name) { ::RemoveTopLevelObject(name); }
