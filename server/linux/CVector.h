#pragma once

#include <cmath>

#include "PluginBase.h"

class CVector
{
public:
    float x, y, z;

    CVector() { x = y = z = 0.0f; }
    CVector(float X, float Y, float Z)
    {
        x = X;
        y = Y;
        z = Z;
    }

    inline CVector(const CVector& src)
    {
        x = src.x;
        y = src.y;
        z = src.z;
    }

    float Magnitude() const { return std::sqrt(MagnitudeSqr()); }
    float Magnitude2D() const { return std::sqrt(MagnitudeSqr2D()); }
    float MagnitudeSqr() const { return x * x + y * y + z * z; }
    float MagnitudeSqr2D() const { return x * x + y * y; }

    void operator=(const CVector& right)
    {
        x = right.x;
        y = right.y;
        z = right.z;
    }

    inline void Set(float X, float Y, float Z)
    {
        x = X;
        y = Y;
        z = Z;
    }

    inline float Heading() const { return std::atan2(-x, y); }
};

inline CVector operator-(const CVector& vecOne, const CVector& vecTwo)
{
    return CVector(vecOne.x - vecTwo.x, vecOne.y - vecTwo.y, vecOne.z - vecTwo.z);
}

inline CVector operator+(const CVector& vecOne, const CVector& vecTwo)
{
    return CVector(vecOne.x + vecTwo.x, vecOne.y + vecTwo.y, vecOne.z + vecTwo.z);
}

inline CVector operator*(const CVector& vec, float multiplier)
{
    return CVector(vec.x * multiplier, vec.y * multiplier, vec.z * multiplier);
}

inline CVector operator*(float multiplier, const CVector& vec)
{
    return CVector(vec.x * multiplier, vec.y * multiplier, vec.z * multiplier);
}

inline float DistanceBetweenPoints(const CVector& pointOne, const CVector& pointTwo)
{
    return (pointTwo - pointOne).Magnitude();
}

VALIDATE_SIZE(CVector, 0xC);
