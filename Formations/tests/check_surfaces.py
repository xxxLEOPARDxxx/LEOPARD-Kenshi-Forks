"""Compile the surface policy and verify that preview and orders use it."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
out = root.parents[2] / "build/FormationsSurfaceCheck"
out.mkdir(parents=True, exist_ok=True)
(out / "surface.cpp").write_text(r'''
#include <cassert>
#include <cstring>
#include <limits>
#include <Windows.h>
#include "SurfacePolicy.h"
struct Ray { Vec3 origin, dir; };
struct Building { unsigned char vtable[8]; BuildingIdentity id; };
Building home = {{}, {0, 3, 5, 71, 8}};
Building foreign = {{}, {0, 4, 5, 71, 8}};
struct Hit { Vec3 point; Vec3 normal; unsigned short group; Building* building; };
Hit hits[3] = {};
int hitCount = 0, casts = 0, heightReads = 0;
unsigned lastMask = 0;
bool PtrOk(const void* ptr) { return ptr != nullptr; }
bool CopyGuarded(void* dst, const void* src, size_t count) { memcpy(dst, src, count); return true; }
void ErrorLog(const char*) { assert(false); }
void* FakePhysHit(void* raw, bool, bool needsGroup, float)
{
    assert(needsGroup);
    return raw;
}
void FakeTrace(void* raw, const Vec3* origin, const Vec3* direction, unsigned mask)
{
    ++casts; lastMask = mask;
    assert(direction->y == -1);
    int best = -1;
    for (int i = 0; i < hitCount; ++i)
        if ((mask & (1u << hits[i].group)) && hits[i].point.y <= origin->y &&
            (best < 0 || hits[i].point.y > hits[best].point.y)) best = i;
    if (best < 0) return;
    auto* bytes = static_cast<unsigned char*>(raw);
    const Hit& hit = hits[best];
    bytes[7] = 1;
    memcpy(bytes + 8, &hit.point, sizeof(Vec3));
    memcpy(bytes + 0x14, &hit.normal, sizeof(Vec3));
    memcpy(bytes + 0x50, &hit.group, sizeof(hit.group));
    memcpy(bytes + 0x58, &hit.building, sizeof(hit.building));
}
void* FakeMouseRay(Ray* out) { *out = {{100, 120, 100}, {0, -1, 0}}; return out; }
unsigned short FakeGroup(void* raw)
{
    unsigned short group;
    memcpy(&group, static_cast<unsigned char*>(raw) + 0x50, sizeof(group));
    return group;
}
void* FakeBuilding(void* raw)
{
    void* building;
    memcpy(&building, static_cast<unsigned char*>(raw) + 0x58, sizeof(building));
    return building;
}
float FakeTerrain(float, float) { ++heightReads; return 10; }
static auto PH_ctor = FakePhysHit;
static auto UT_trace = FakeTrace;
static auto UT_getMouseRay = FakeMouseRay;
static auto PH_group = FakeGroup;
static auto PH_getBuilding = FakeBuilding;
static auto UT_terrainHeight = FakeTerrain;
bool CursorToGround(Vec3& pos) { pos = {100, 10, 100}; return true; }
#include "Surface.h"

int main()
{
    const SurfacePoint floor2{{100, 54, 100}, home.id, 2};
    const SurfacePoint sameFloor{{110, 53, 105}, home.id, 2};
    const SurfacePoint downstairs{{110, 12, 105}, home.id, 1};
    const SurfacePoint sameHeightOtherHouse{{110, 54, 105}, foreign.id, 2};
    const SurfacePoint roof{{110, 54, 105}, home.id, RoofFloor};
    const SurfacePoint terrain{{110, 18, 105}, {}, 0};
    const SurfacePoint slope{{110, 0, 105}, {}, 0};
    assert(SameSurface(floor2, sameFloor));
    assert(!SameSurface(floor2, downstairs));
    assert(!SameSurface(floor2, sameHeightOtherHouse));
    assert(!SameSurface(floor2, roof));
    assert(!SameSurface(floor2, terrain));
    assert(SameSurface(terrain, slope));
    assert(ValidSlot(floor2, sameFloor));
    assert(!ValidSlot(floor2, {{110, 20, 105}, home.id, 2}));
    assert(!ValidSlot(floor2, {{110, std::numeric_limits<float>::quiet_NaN(), 105}, home.id, 2}));
    assert(!ValidSlot(floor2, downstairs));
    assert(ValidSlot(terrain, slope));
    assert(ReachedDestination({100, 54, 100}, {101, 57, 101}));
    assert(!ReachedDestination({100, 12, 100}, {100, 54, 100}));
    assert(!ReachedDestination({100, 54, 100}, {110, 54, 100}));

    SurfacePoint cursor;
    assert(!CursorTarget(&floor2.point, cursor));
    const Vec3 outdoor{100, 11, 100};
    assert(CursorTarget(&outdoor, cursor) && !cursor.building && cursor.point.y == 10);
    heightReads = 0;
    RO_getHandle = [](const void* entity) { return entity; };
    InitSurfaces([](int group) { return group >= 9 && group <= 12 ? group - 9 : 0; });
    assert(HasSurfaceApi());
    hits[0] = {{100, 54, 100}, {0, 1, 0}, 11, &home};
    hits[1] = {{100, 58, 100}, {0, 1, 0}, 12, &home};
    hits[2] = {{100, 10, 100}, {0, 1, 0}, 2, nullptr};
    assert((hitCount = 1) && CursorTarget(nullptr, cursor));
    assert(cursor.point.y == 54 && SameSurface(cursor, floor2));
    SurfaceHit hit;
    hitCount = 3;
    assert(ProjectSlot(cursor, sameFloor.point, hit));
    assert(lastMask == (1u << 11) && hit.surface.point.y == 54 && hit.building == &home);
    hits[0].building = &foreign;
    assert(!ProjectSlot(cursor, sameFloor.point, hit));
    hits[0].building = &home;
    hits[0].point.y = 31;
    assert(!ProjectSlot(cursor, sameFloor.point, hit));
    assert(heightReads == 0 && casts == 4);
    assert(ProjectSlot(terrain, slope.point, hit) && !hit.building && heightReads == 1);
}
''', encoding="utf-8")
vc = Path("C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat")
bat = out / "build.cmd"
bat.write_text(
    f'@echo off\ncall "{vc}" >nul\ncl /nologo /EHsc /std:c++17 /MT /I"{root}" surface.cpp /Fe:surface.exe\n',
    encoding="utf-8",
)
subprocess.run(["cmd.exe", "/c", str(bat)], cwd=out, check=True)
subprocess.run([str(out / "surface.exe")], cwd=out, check=True)
formation = (root / "Formations.cpp").read_text(encoding="utf-8-sig")
ghost = (root / "Ghost.h").read_text(encoding="utf-8-sig")
advance = (root / "Advance.h").read_text(encoding="utf-8-sig")
assert "ProjectSlot(" in formation and "ProjectSlot(" in ghost and "ProjectSlot(" in advance
assert "CursorToGround(g_dragA" not in formation
assert "const bool validRelease = SampleDragEnd(" in formation
assert "SameSurface(g_advTo, support.surface)" in advance
assert "UT_terrainHeight(" not in ghost and "UT_terrainHeight(" not in advance
print("Formations surface policy, upper-floor orders and shared preview pipeline PASS")
