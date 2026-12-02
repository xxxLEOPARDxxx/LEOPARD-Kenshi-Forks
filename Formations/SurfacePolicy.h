#pragma once

#include <cmath>
#include <cstdint>

struct Vec3 { float x, y, z; };
struct BuildingIdentity
{
    std::uint32_t type, container, containerSerial, index, serial;
    explicit operator bool() const { return index || serial; }
    bool operator==(const BuildingIdentity& other) const
    {
        return type == other.type && container == other.container &&
               containerSerial == other.containerSerial && index == other.index && serial == other.serial;
    }
};
struct SurfacePoint
{
    Vec3 point;
    BuildingIdentity building;
    int floor;
};

static constexpr float FloorTolerance = 12.0f;

inline bool FinitePoint(const Vec3& p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

inline bool SameSurface(const SurfacePoint& a, const SurfacePoint& b)
{
    return a.building == b.building && a.floor == b.floor;
}

inline bool ValidSlot(const SurfacePoint& anchor, const SurfacePoint& slot)
{
    return SameSurface(anchor, slot) && FinitePoint(slot.point) &&
           (!anchor.building || std::fabs(slot.point.y - anchor.point.y) <= FloorTolerance);
}

inline float DistanceXZSquared(const Vec3& a, const Vec3& b)
{
    const float x = a.x - b.x, z = a.z - b.z;
    return x * x + z * z;
}

inline bool ReachedDestination(const Vec3& a, const Vec3& b)
{
    return DistanceXZSquared(a, b) < 36.0f && std::fabs(a.y - b.y) <= FloorTolerance;
}
