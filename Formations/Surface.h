#pragma once

// Floor collision groups used by UtilityT::getFloorHeight, plus terrain and
// the roof group handled separately by UtilityT::getFloorNumber.
static constexpr unsigned WalkableMask = 0x087f9e04u;
static constexpr unsigned TerrainGroup = 2, RoofGroup = 27;
static constexpr int RoofFloor = 5;
using FloorForGroup = int (*)(int);
using GetObjectHandle = const void* (*)(const void*);
static GetObjectHandle RO_getHandle = nullptr;
static void* (*Hand_getCharacter)(const void*) = nullptr;
static unsigned g_floorMasks[RoofFloor + 1] = {};
static int g_floorByGroup[32] = {};
static bool g_surfaceReady = false;

struct SurfaceHit
{
    SurfacePoint surface;
    void* building; // borrowed for the synchronous native order only
};

struct CharacterRef { alignas(8) unsigned char handle[0x20]; bool valid; };

static CharacterRef RememberCharacter(void* character)
{
    CharacterRef ref = {};
    if (!PtrOk(character) || !RO_getHandle || !Hand_getCharacter) return ref;
    __try { ref.valid = CopyGuarded(ref.handle, RO_getHandle(character), sizeof(ref.handle)); }
    __except (EXCEPTION_EXECUTE_HANDLER) { ref.valid = false; }
    return ref;
}

static void* ResolveCharacter(const CharacterRef& ref)
{
    if (!ref.valid) return nullptr;
    __try { return Hand_getCharacter(ref.handle); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

static bool HasSurfaceApi()
{
    return g_surfaceReady;
}
static bool HasCursorSurfaceApi() { return HasSurfaceApi() && UT_getMouseRay; }

static void InitSurfaces(FloorForGroup floorForGroup)
{
    if (!PH_ctor || !UT_trace || !PH_group || !PH_getBuilding || !floorForGroup || !RO_getHandle) return;
    __try
    {
        for (unsigned group = 0; group < 32; ++group)
        {
            if (group == TerrainGroup || !(WalkableMask & (1u << group))) continue;
            const int floor = group == RoofGroup ? RoofFloor : floorForGroup(group);
            if (floor < 0 || floor > RoofFloor) return;
            g_floorByGroup[group] = floor;
            g_floorMasks[floor] |= 1u << group;
        }
        g_surfaceReady = true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { ErrorLog("formation: could not read native floor groups"); }
}

static bool TraceSurface(const Ray& ray, unsigned mask, SurfaceHit& result, bool* aborted = nullptr)
{
    if (!mask || !FinitePoint(ray.origin) || !FinitePoint(ray.dir)) return false;
    alignas(8) unsigned char hit[0x60] = {};
    __try
    {
        PH_ctor(hit, false, true, -99.0f); // needsGroup=true
        // rayTrace adjusts low hits to the water plane; use the raw trace.
        UT_trace(hit, &ray.origin, &ray.dir, mask);
        if (hit[4]) { if (aborted) *aborted = true; return false; }
        if (!hit[7]) return false;
        const unsigned group = PH_group(hit);
        if (group >= 32 || !(mask & (1u << group))) return false;
        Vec3 point, normal;
        memcpy(&point, hit + 8, sizeof(point));
        memcpy(&normal, hit + 0x14, sizeof(normal));
        if (!FinitePoint(point) || !(normal.y >= 0.35f)) return false;
        result = {{point, {}, 0}, nullptr};
        if (group == TerrainGroup) return true;

        void* building = PH_getBuilding(hit);
        if (!PtrOk(building)) return false;
        const auto* handle = static_cast<const unsigned char*>(RO_getHandle(building));
        BuildingIdentity identity = {};
        if (!handle || !CopyGuarded(&identity, handle + 8, sizeof(identity)) || !identity)
            return false;
        result = {{point, identity, g_floorByGroup[group]}, building};
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        static volatile LONG reported = 0;
        if (!InterlockedExchange(&reported, 1)) ErrorLog("formation: the native floor trace faulted");
        return false;
    }
}

static bool TerrainAt(Vec3& pos)
{
    if (!UT_terrainHeight || !FinitePoint(pos)) return false;
    __try { pos.y = UT_terrainHeight(pos.x, pos.z); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return std::isfinite(pos.y);
}

static bool SurfaceBelow(const Vec3& at, SurfaceHit& hit)
{
    if (HasSurfaceApi() && FinitePoint(at) &&
        TraceSurface({{at.x, at.y + 8.0f, at.z}, {0, -1, 0}}, WalkableMask, hit) &&
        std::fabs(hit.surface.point.y - at.y) <= FloorTolerance)
        return true;
    Vec3 terrain = at;
    if (!TerrainAt(terrain) || std::fabs(terrain.y - at.y) > FloorTolerance)
        return false;
    hit = {{terrain, {}, 0}, nullptr};
    return true;
}

static bool CursorTarget(const Vec3* selectedPosition, SurfacePoint& result)
{
    if (HasCursorSurfaceApi())
    {
        Ray ray = {};
        __try { UT_getMouseRay(&ray); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
        SurfaceHit hit;
        if (!TraceSurface(ray, WalkableMask, hit)) return false;
        result = hit.surface;
        return true;
    }

    // Older runtimes can still use the outdoor fallback. Without a floor
    // trace, do not guess a destination for someone above the terrain.
    Vec3 terrain;
    if (!selectedPosition) return false;
    terrain = *selectedPosition;
    if (!TerrainAt(terrain) || std::fabs(terrain.y - selectedPosition->y) > FloorTolerance ||
        !CursorToGround(result.point))
        return false;
    result.building = {};
    result.floor = 0;
    return true;
}

static bool ProjectSlot(const SurfacePoint& anchor, const Vec3& slot, SurfaceHit& hit, bool* aborted = nullptr)
{
    const Vec3 seed = {slot.x, anchor.point.y, slot.z};
    if (anchor.building)
        return HasSurfaceApi() && anchor.floor >= 0 && anchor.floor <= RoofFloor &&
               TraceSurface({{seed.x, seed.y + 8.0f, seed.z}, {0, -1, 0}}, g_floorMasks[anchor.floor], hit, aborted) &&
               ValidSlot(anchor, hit.surface);
    Vec3 point = seed;
    if (!TerrainAt(point)) return false;
    hit = {{point, {}, 0}, nullptr};
    return true;
}
