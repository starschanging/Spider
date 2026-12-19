#pragma once

#include <cmath>

namespace geo
{
constexpr double kPi                 { 3.14159265358979323846 };
constexpr double kEarthRadiusMeters  { 6371000.0 };
constexpr double kDegreesInHalfTurn  { 180.0 };
constexpr double kDegreesInTurn      { 360.0 };
constexpr double kMetersPerDegreeLat { 111320.0 };

inline double ToRadians(double degrees)
{
    return degrees * kPi / kDegreesInHalfTurn;
}

inline double ToDegrees(double radians)
{
    return radians * kDegreesInHalfTurn / kPi;
}

inline double DistanceMeters(double lat1, double lon1, double lat2, double lon2)
{
    const double halfLat { ToRadians(lat2 - lat1) / 2.0 };
    const double halfLon { ToRadians(lon2 - lon1) / 2.0 };
    const double a { std::sin(halfLat) * std::sin(halfLat)
        + std::cos(ToRadians(lat1)) * std::cos(ToRadians(lat2)) * std::sin(halfLon) * std::sin(halfLon) };
    return 2.0 * kEarthRadiusMeters * std::asin(std::sqrt(a));
}

inline void Destination(double lat, double lon, double bearingDegrees, double meters, double &outLat, double &outLon)
{
    const double angular { meters / kEarthRadiusMeters };
    const double bearing { ToRadians(bearingDegrees) };
    const double lat1    { ToRadians(lat) };
    const double lon1    { ToRadians(lon) };
    const double lat2 { std::asin(std::sin(lat1) * std::cos(angular) + std::cos(lat1) * std::sin(angular) * std::cos(bearing)) };
    const double lon2 { lon1 + std::atan2(std::sin(bearing) * std::sin(angular) * std::cos(lat1),
        std::cos(angular) - std::sin(lat1) * std::sin(lat2)) };
    outLat = ToDegrees(lat2);
    outLon = ToDegrees(lon2);
}

inline double BearingDegrees(double lat1, double lon1, double lat2, double lon2)
{
    const double dLon { ToRadians(lon2 - lon1) };
    const double y    { std::sin(dLon) * std::cos(ToRadians(lat2)) };
    const double x { std::cos(ToRadians(lat1)) * std::sin(ToRadians(lat2))
        - std::sin(ToRadians(lat1)) * std::cos(ToRadians(lat2)) * std::cos(dLon) };
    return std::fmod(ToDegrees(std::atan2(y, x)) + kDegreesInTurn, kDegreesInTurn);
}
}
