"""Exercise the AI tab, the engine mode, MCM overrides and save compatibility."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
VCVARS = Path(r'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat')
SHARED = ROOT.parents[2] / 'shared'
FIXTURE = r'''
#include "Formations.cpp"
#include <map>
#include <string>

namespace {
alignas(void*) unsigned char faction[0x248], activePlatoon[0xA8], platoon[8], data[0x180];
void* vtable[12];
struct IdataNode { char padding[0x28]; int mode; } modeNode;
int followerOne, followerTwo, leader, menuLine;
struct CharacterList { void* reserved; int count; void** items; };
void* players[] = {&leader, &followerOne, &followerTwo};
CharacterList playerList = {nullptr, 3, players};
GStr squadName;
int* picker;
std::map<std::string, int> aiChoices, mcmChoices;
int aiChoiceCount;
MCM_GetIntFn mcmGet;
MCM_SetIntFn mcmSet;
void* mcmRow;
const Vec3 nativeOffset {101, 0, 0};
const Vec3 stockMilitary {31, 0, -11}, stockCaravan {43, 0, 0};
int cachedNativeMode, notifications;
bool nativeOffsetsDirty;
int failures;

void Check(bool ok, const char* message)
{
    if (!ok) { fprintf(stderr, "%s\n", message); ++failures; }
}

void* GetFaction(void*) { return faction; }
void* GetSquad(void*) { return activePlatoon; }
const void* SquadName(void*) { return &squadName; }
const void* GetPlayers(void*) { return &playerList; }
const Vec3* OriginalOffset(void*, void*) { return &nativeOffset; }
void* GetBlackboard(void* target) { return target == platoon ? &cachedNativeMode : nullptr; }
void NotifyFormation(void* bb)
{
    if (bb == &cachedNativeMode)
    {
        nativeOffsetsDirty = true;
        ++notifications;
    }
}
const Vec3* CachedStockOffset(void*, void*)
{
    if (nativeOffsetsDirty)
    {
        cachedNativeMode = modeNode.mode;
        nativeOffsetsDirty = false;
    }
    return cachedNativeMode == 2 ? &stockMilitary : &stockCaravan;
}
bool SaveWithMilitary(void*, const void*) { return modeNode.mode == 2; }

unsigned char* GetIdataNode(void* map, const void* key)
{
    char name[32];
    if (map != data + 0x178 || !GStrRead(key, name, sizeof(name)) || strcmp(name, "squad formation") != 0) return nullptr;
    return reinterpret_cast<unsigned char*>(&modeNode);
}

void* AddDropBox(void*, const void*, int, int* value, bool, float)
{
    picker = value;
    return &menuLine;
}

void AddAiValue(void*, const void* label, int value)
{
    char name[96];
    if (GStrRead(label, name, sizeof(name))) aiChoices[name] = value;
    ++aiChoiceCount;
}

void AddChoice(const char* label, int value)
{
    GStr entry;
    char storage[96];
    GStrSet(entry, label, storage, sizeof(storage));
    hook_addAValue(&menuLine, &entry, value);
}

void __cdecl CaptureMcm(MCM_Api*, const char*, const char*, MCM_GetIntFn get,
                        MCM_SetIntFn set, void* context, const int* values,
                        const char* const* labels, int count, unsigned)
{
    mcmGet = get;
    mcmSet = set;
    mcmRow = context;
    for (int i = 0; i < count; ++i) mcmChoices[labels[i]] = values[i];
}

void* GetTestPath(void*, void* out, const void*)
{
    char unused[1];
    GStrSet(*static_cast<GStr*>(out), "Formations.save", unused, sizeof(unused));
    return out;
}

void Tick()
{
    g_followTickAt = GetTickCount() - 500;
    FollowTick();
}
}

int main()
{
    static int released = 0;
    SFS_releaseString = [](GStr*) { ++released; };
    const auto longPath = [](void*, void* out, const void*) -> void* {
        static char path[] = "D:/a/long/game/save/Formations.save";
        auto* value = static_cast<GStr*>(out);
        value->ptr = path;
        value->size = value->cap = strlen(path);
        return value;
    };
    char fullPath[96], shortBuffer[10];
    Check(FollowPathOf(longPath, nullptr, fullPath, sizeof(fullPath)) &&
          strcmp(fullPath, "D:/a/long/game/save/Formations.save") == 0 && released == 1,
          "copied native save paths are released");
    Check(!FollowPathOf(longPath, nullptr, shortBuffer, sizeof(shortBuffer)) && released == 2,
          "native save paths are released even if they do not fit the caller's buffer");
    SFS_releaseString = nullptr;

    // Steam refreshAI 0x495bab / 0x495c04 / 0x495c5d registers 0 / 2 / 1.
    // Independent literals below are the native ABI and the Formations 1 file format.
    vtable[0x58 / sizeof(void*)] = reinterpret_cast<void*>(&GetFaction);
    auto* table = vtable;
    memcpy(platoon, &table, sizeof(table));
    void* ptr = data;
    memcpy(faction + 0x240, &ptr, sizeof(ptr));
    ptr = platoon;
    memcpy(activePlatoon + 0x78, &ptr, sizeof(ptr));
    ptr = players;
    memcpy(activePlatoon + 0x60, &ptr, sizeof(ptr));
    ptr = &leader;
    memcpy(activePlatoon + 0xA0, &ptr, sizeof(ptr));
    int count = 3;
    memcpy(activePlatoon + 0x58, &count, sizeof(count));
    char unused[1];
    GStrSet(squadName, "Squad", unused, sizeof(unused));
    g_playerIface = &playerList;
    PI_getAllPlayerCharacters = &GetPlayers;
    CH_getPlatoon = &GetSquad;
    AP_getName = &SquadName;
    GD_idataIndex = &GetIdataNode;
    PL_getBlackboard = &GetBlackboard;
    BB_notifyFormation = &NotifyFormation;
    orig_bbOffset = &OriginalOffset;
    orig_setLineDropBox = &AddDropBox;
    orig_addAValue = &AddAiValue;
    SFS_readFile = SFS_writeFile = &GetTestPath;
    g_followLang = 1;

    modeNode.mode = 1;
    Tick();
    Check(g_followDefault == 2, "native Caravan loads without a sidecar as the Caravan label");
    Check(modeNode.mode == 1, "initializing from stock Caravan keeps native mode 1");
    FollowClear();
    modeNode.mode = 2;
    Tick();
    Check(g_followDefault == 1, "native Military loads without a sidecar as the Military label");
    Check(modeNode.mode == 2, "initializing from stock Military keeps native mode 2");
    Check(notifications == 0, "matching native defaults avoid rebuilding offsets");

    hook_setLineDropBox(nullptr, nullptr, 0, &modeNode.mode, false, 0.3f);
    AddChoice("Random", 0);
    AddChoice("Military", 2);
    Check(aiChoiceCount == 0, "populate the extended list after all three stock rows arrive");
    AddChoice("Caravan", 1);
    const auto military = aiChoices.find("Военным");
    const auto caravan = aiChoices.find("Караванным");
    Check(picker == &g_followDefault && military != aiChoices.end() && caravan != aiChoices.end(),
          "the Russian AI selector exposes both stock layouts with plugin IDs");
    Check(aiChoiceCount == 13 && aiChoices.size() == 13, "AI selector gets each offered shape once");
    if (military != aiChoices.end() && caravan != aiChoices.end())
    {
        orig_bbOffset = &CachedStockOffset;
        *picker = caravan->second;
        nativeOffsetsDirty = true;
        Check(hook_bbOffset(nullptr, &followerOne) == &stockMilitary, "the native cache can consume the UI notification before sync");
        Tick();
        Check(modeNode.mode == 1, "selecting Russian Caravan writes native mode 1");
        Check(hook_bbOffset(nullptr, &followerOne) == &stockCaravan && notifications == 1,
              "switching to Caravan rebuilds the native offset even after early consumption");
        const int beforeSteady = notifications;
        Tick();
        Check(notifications == beforeSteady, "steady stock mode sends no duplicate notifications");
        *picker = military->second;
        nativeOffsetsDirty = true;
        Check(hook_bbOffset(nullptr, &followerOne) == &stockCaravan, "the native cache has consumed the next UI notification with mode 1");
        orig_sfsSaveGame = &SaveWithMilitary;
        Check(hook_sfsSaveGame(nullptr, nullptr) && hook_bbOffset(nullptr, &followerOne) == &stockMilitary,
              "saving immediately after selecting Military writes native mode 2 and refreshes the cache");
        const int beforeCustom = notifications;
        *picker = aiChoices.at("Клином");
        Tick();
        Check(modeNode.mode == 2, "custom default uses native Military fallback");
        Check(notifications == beforeCustom, "shape changes that keep the native mode do not rebuild native offsets");
        orig_bbOffset = &OriginalOffset;
    }

    MCM_Api api{};
    api.version = 4;
    api.choiceFn = &CaptureMcm;
    FollowRows(&api, nullptr);
    char error[64] = {};
    int selected = -1;
    mcmSet(mcmRow, mcmChoices.at("Военным"), error, sizeof(error));
    Tick();
    mcmGet(mcmRow, &selected);
    const Vec3* militaryOffset = hook_bbOffset(nullptr, &followerOne);
    Check(selected == 2 && militaryOffset->x == 31 && militaryOffset->z != 0,
          "MCM Military retains its choice ID and puts two followers abreast");
    mcmSet(mcmRow, mcmChoices.at("Караванным"), error, sizeof(error));
    Tick();
    mcmGet(mcmRow, &selected);
    const Vec3* caravanOffset = hook_bbOffset(nullptr, &followerOne);
    Check(selected == 3 && caravanOffset->x == 43 && caravanOffset->z == 0,
          "MCM Caravan retains its choice ID and keeps followers in one file");
    mcmSet(mcmRow, 0, error, sizeof(error));
    *picker = military->second;
    Tick();
    Check(hook_bbOffset(nullptr, &followerOne) == &nativeOffset,
          "MCM Default restores native offsets for a native default");

    FILE* file = nullptr;
    fopen_s(&file, "Formations.save", "wb");
    fputs("Formations 1\ndefault\t1\nsquad\t2\tSquad\n", file);
    fclose(file);
    FollowClear();
    modeNode.mode = 1;
    FollowRead(nullptr);
    Tick();
    Check(g_followDefault == 1 && modeNode.mode == 2 && FollowPickGet("Squad") == 2,
          "old sidecars keep Military as default and Caravan as a squad override");
    Check(hook_bbOffset(nullptr, &followerOne) != &nativeOffset, "loaded override publishes its follower offsets");
    FollowWrite(nullptr);
    FollowClear();
    Check(hook_bbOffset(nullptr, &followerOne) == &nativeOffset, "clearing a save drops its published overrides immediately");
    FollowRead(nullptr);
    Check(g_followDefault == 1 && FollowPickGet("Squad") == 2,
          "native translation does not change stable persisted plugin IDs");
    printf("Formations follow mode checks, %d failed\n", failures);
    return failures != 0;
}
'''

with tempfile.TemporaryDirectory(prefix='formations-follow-modes-') as tmp:
    out = Path(tmp)
    (out / 'follow_modes.cpp').write_text(FIXTURE, encoding='utf-8')
    bat = out / 'build.cmd'
    bat.write_text(
        f'@echo off\ncall "{VCVARS}" >nul\n'
        f'cl /nologo /std:c++17 /EHa /utf-8 /MT /I"{ROOT}" /I"{SHARED}" follow_modes.cpp kernel32.lib user32.lib\n',
        encoding='utf-8',
    )
    env = os.environ.copy()
    env.pop('NoDefaultCurrentDirectoryInExePath', None)
    subprocess.run(['cmd.exe', '/c', str(bat)], cwd=out, env=env, check=True)
    subprocess.run([str(out / 'follow_modes.exe')], cwd=out, check=True)
