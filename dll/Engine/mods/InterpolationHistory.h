#pragma once
// Interpolation history rules, free of hooks so tests can drive them with made-up ticks.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/UnrealMath.h"

namespace t8e::InterpolationHistory {

using Frame = Gameplay::VisualFrame;
using Transform = unreal::FTransform;

// A move this large in one 60 Hz tick is a reposition (round reset, camera cut), not motion.
constexpr double JumpDistance = 200.0; // cm
constexpr double JumpDegrees = 45.0;

struct Track {
    unreal::FVector PreviousLocation, TargetLocation;
    unreal::FRotator PreviousRotation, TargetRotation;
    uint32_t Tick = 0; // gameplay tick Target belongs to; 0 = no history
};

inline bool Finite(const unreal::FVector& v) { return std::isfinite(v.X) && std::isfinite(v.Y) && std::isfinite(v.Z); }
inline bool Finite(const unreal::FRotator& r)
{
    return std::isfinite(r.Pitch) && std::isfinite(r.Yaw) && std::isfinite(r.Roll);
}

inline bool Jumped(const Track& track, const unreal::FVector& location, const unreal::FRotator& rotation)
{
    const double dx = location.X - track.TargetLocation.X, dy = location.Y - track.TargetLocation.Y,
                 dz = location.Z - track.TargetLocation.Z;
    auto turn = [](double from, double to) { return std::fabs(unreal::Math::NormalizeAxis(to - from)); };
    return dx * dx + dy * dy + dz * dz > JumpDistance * JumpDistance
        || (std::max)({ turn(track.TargetRotation.Pitch, rotation.Pitch), turn(track.TargetRotation.Yaw, rotation.Yaw),
                      turn(track.TargetRotation.Roll, rotation.Roll) })
               > JumpDegrees;
}

// Blends only consecutive ticks; after a gap or a jump the real state is shown.
inline void Sample(Track& track, Frame frame, unreal::FVector& location, unreal::FRotator& rotation)
{
    const bool consecutive = track.Tick != 0 && (frame.Tick == track.Tick || frame.Tick == track.Tick + 1);
    if (!consecutive || (frame.Tick != track.Tick && Jumped(track, location, rotation))) {
        track.PreviousLocation = track.TargetLocation = location;
        track.PreviousRotation = track.TargetRotation = rotation;
        track.Tick = frame.Tick;
        return;
    }
    if (frame.Tick != track.Tick) {
        track.PreviousLocation = track.TargetLocation;
        track.PreviousRotation = track.TargetRotation;
        track.TargetLocation = location;
        track.TargetRotation = rotation;
        track.Tick = frame.Tick;
    }
    location = unreal::VLerp(track.PreviousLocation, track.TargetLocation, frame.Alpha);
    rotation = unreal::RLerp(track.PreviousRotation, track.TargetRotation, frame.Alpha, true);
}

struct Pose {
    std::vector<Transform> Previous, Target;
    uint32_t Tick = 0; // gameplay tick Target belongs to; 0 = no history
    const void* Mesh = nullptr;
    const void* Animation = nullptr;
    bool HasPair = false; // Previous and Target are consecutive ticks of the same mesh
};

// Same rules for a skeleton. Returns true when bones was overwritten with a blend.
inline bool UpdatePose(Pose& pose, Transform* bones, int count, const void* mesh, const void* animation,
                       bool evaluated, Frame frame)
{
    if (frame.Tick == 0 || count <= 0 || !bones)
        return false;
    const bool sameSource = pose.Tick != 0 && pose.Mesh == mesh && pose.Animation == animation
                            && pose.Target.size() == static_cast<size_t>(count);
    if (sameSource && frame.Tick < pose.Tick)
        return false; // an older tick's pose finishing late
    if (!sameSource || frame.Tick > pose.Tick + 1) {
        if (evaluated) { // new mesh, animation, bone count or a gap: restart without blending
            pose.Target.assign(bones, bones + count);
            pose.Mesh = mesh;
            pose.Animation = animation;
            pose.Tick = frame.Tick;
            pose.HasPair = false;
        }
        return false;
    }
    if (frame.Tick != pose.Tick) {
        if (!evaluated)
            return false;
        pose.Previous.swap(pose.Target);
        pose.Target.assign(bones, bones + count);
        pose.Tick = frame.Tick;
        pose.HasPair = true;
    }
    if (!pose.HasPair)
        return false;
    for (int i = 0; i < count; ++i)
        unreal::TLerp(pose.Previous[i], pose.Target[i], frame.Alpha, bones[i]);
    return true;
}

} // namespace t8e::InterpolationHistory
