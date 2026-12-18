#pragma once
// Native, thread-safe versions of the KismetMathLibrary blends VLerp, RLerp and TLerp.

#include <algorithm>
#include <cmath>

namespace unreal {

struct FVector {
    double X = 0, Y = 0, Z = 0;
};
struct FRotator {
    double Pitch = 0, Yaw = 0, Roll = 0;
};
struct FQuat {
    double X = 0, Y = 0, Z = 0, W = 1;
};

// UE5 FTransform (double): quaternion (x, y, z, w), translation and scale, each 4 doubles.
struct FTransform {
    double Rotation[4];
    double Translation[4];
    double Scale[4];
};
static_assert(sizeof(FTransform) == 0x60);

namespace Math {

constexpr double Pi = 3.1415926535897932384626433832795;

// FMath::FastAsin (UnrealMathUtility.h): 7th-degree minimax approximation, float constants.
inline double FastAsin(double value)
{
    constexpr double HalfPi = 1.5707963050;
    const bool nonNegative = value >= 0.0;
    const double x = std::fabs(value);
    double omx = 1.0 - x;
    if (omx < 0.0)
        omx = 0.0;
    const double root = std::sqrt(omx);
    double result = ((((((-0.0012624911 * x + 0.0066700901) * x - 0.0170881256) * x + 0.0308918810) * x
                       - 0.0501743046) * x + 0.0889789874) * x - 0.2145988016) * x + HalfPi;
    result *= root; // acos(|x|)
    return nonNegative ? HalfPi - result : result - HalfPi;
}

// TRotator::NormalizeAxis: (-180, 180]
inline double NormalizeAxis(double angle)
{
    angle = std::fmod(angle, 360.0);
    if (angle < 0.0)
        angle += 360.0;
    if (angle > 180.0)
        angle -= 360.0;
    return angle;
}

// TRotator::Quaternion (scalar path)
inline FQuat ToQuat(const FRotator& r)
{
    constexpr double HalfDegToRad = Pi / 180.0 / 2.0;
    const double p = std::fmod(r.Pitch, 360.0) * HalfDegToRad;
    const double y = std::fmod(r.Yaw, 360.0) * HalfDegToRad;
    const double ro = std::fmod(r.Roll, 360.0) * HalfDegToRad;
    const double sp = std::sin(p), cp = std::cos(p);
    const double sy = std::sin(y), cy = std::cos(y);
    const double sr = std::sin(ro), cr = std::cos(ro);
    return { cr * sp * sy - sr * cp * cy, -cr * sp * cy - sr * cp * sy, cr * cp * sy - sr * sp * cy,
             cr * cp * cy + sr * sp * sy };
}

// TQuat::Rotator
inline FRotator ToRotator(const FQuat& q)
{
    constexpr double RadToDeg = 180.0 / Pi;
    constexpr double SingularityThreshold = 0.4999995;
    const double singularityTest = q.Z * q.X - q.W * q.Y;
    const double yawY = 2.0 * (q.W * q.Z + q.X * q.Y);
    const double yawX = 1.0 - 2.0 * (q.Y * q.Y + q.Z * q.Z);
    FRotator r;
    if (singularityTest < -SingularityThreshold) {
        r.Pitch = -90.0;
        r.Yaw = std::atan2(yawY, yawX) * RadToDeg;
        r.Roll = NormalizeAxis(-r.Yaw - 2.0 * std::atan2(q.X, q.W) * RadToDeg);
    } else if (singularityTest > SingularityThreshold) {
        r.Pitch = 90.0;
        r.Yaw = std::atan2(yawY, yawX) * RadToDeg;
        r.Roll = NormalizeAxis(r.Yaw - 2.0 * std::atan2(q.X, q.W) * RadToDeg);
    } else {
        r.Pitch = FastAsin(2.0 * singularityTest) * RadToDeg;
        r.Yaw = std::atan2(yawY, yawX) * RadToDeg;
        r.Roll = std::atan2(-2.0 * (q.W * q.X + q.Y * q.Z), 1.0 - 2.0 * (q.X * q.X + q.Y * q.Y)) * RadToDeg;
    }
    return r;
}

// TQuat::Slerp = Slerp_NotNormalized(...).GetNormalized()
inline FQuat Slerp(const FQuat& a, const FQuat& b, double t)
{
    const double rawCosom = a.X * b.X + a.Y * b.Y + a.Z * b.Z + a.W * b.W;
    const double cosom = rawCosom >= 0.0 ? rawCosom : -rawCosom;
    double scale0, scale1;
    if (cosom < 0.9999) {
        const double omega = std::acos(cosom);
        const double invSin = 1.0 / std::sin(omega);
        scale0 = std::sin((1.0 - t) * omega) * invSin;
        scale1 = std::sin(t * omega) * invSin;
    } else {
        scale0 = 1.0 - t;
        scale1 = t;
    }
    if (rawCosom < 0.0)
        scale1 = -scale1;
    FQuat r { scale0 * a.X + scale1 * b.X, scale0 * a.Y + scale1 * b.Y, scale0 * a.Z + scale1 * b.Z,
              scale0 * a.W + scale1 * b.W };
    const double size = r.X * r.X + r.Y * r.Y + r.Z * r.Z + r.W * r.W;
    if (size >= 1e-8) { // TQuat::GetNormalized(UE_SMALL_NUMBER)
        const double scale = 1.0 / std::sqrt(size);
        r = { r.X * scale, r.Y * scale, r.Z * scale, r.W * scale };
    } else {
        r = {};
    }
    return r;
}

inline void NormalizeQuat(double q[4])
{
    const double size = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    if (size >= 1e-8) {
        const double scale = 1.0 / std::sqrt(size);
        for (int i = 0; i < 4; ++i)
            q[i] *= scale;
    } else {
        q[0] = q[1] = q[2] = 0.0;
        q[3] = 1.0;
    }
}

} // namespace Math

inline FVector VLerp(const FVector& a, const FVector& b, float alpha)
{
    return { a.X + (b.X - a.X) * alpha, a.Y + (b.Y - a.Y) * alpha, a.Z + (b.Z - a.Z) * alpha };
}

inline FRotator RLerp(const FRotator& a, const FRotator& b, float alpha, bool shortestPath)
{
    if (shortestPath)
        return Math::ToRotator(Math::Slerp(Math::ToQuat(a), Math::ToQuat(b), alpha));
    return { a.Pitch + alpha * (b.Pitch - a.Pitch), a.Yaw + alpha * (b.Yaw - a.Yaw), a.Roll + alpha * (b.Roll - a.Roll) };
}

// UKismetMathLibrary::TLerp in QuatInterp mode; native because bones run on worker threads (ProcessEvent is unsafe there).
inline void TLerp(const FTransform& a, const FTransform& b, float alpha, FTransform& out)
{
    constexpr double ZeroAnimWeight = 0.00001;
    double qa[4] = { a.Rotation[0], a.Rotation[1], a.Rotation[2], a.Rotation[3] };
    double qb[4] = { b.Rotation[0], b.Rotation[1], b.Rotation[2], b.Rotation[3] };
    Math::NormalizeQuat(qa);
    Math::NormalizeQuat(qb);

    if (alpha <= ZeroAnimWeight) {
        out = a;
        std::copy(qa, qa + 4, out.Rotation);
        return;
    }
    if (alpha >= 1.0 - ZeroAnimWeight) {
        out = b;
        std::copy(qb, qb + 4, out.Rotation);
        return;
    }

    const double dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    const double bias = dot >= 0.0 ? 1.0 : -1.0;
    for (int i = 0; i < 4; ++i)
        out.Rotation[i] = qb[i] * alpha + qa[i] * (bias * (1.0 - alpha));
    Math::NormalizeQuat(out.Rotation);
    for (int i = 0; i < 3; ++i) {
        out.Translation[i] = a.Translation[i] + (b.Translation[i] - a.Translation[i]) * alpha;
        out.Scale[i] = a.Scale[i] + (b.Scale[i] - a.Scale[i]) * alpha;
    }
    out.Translation[3] = a.Translation[3];
    out.Scale[3] = a.Scale[3];
}

} // namespace unreal
