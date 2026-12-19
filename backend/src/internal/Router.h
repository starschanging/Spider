#pragma once

#include "Types.h"

#include <string>
#include <unordered_set>
#include <vector>

struct RouteOptions
{
    double targetKm     { 10.0 };
    double toleranceKm  { 0.5 };
    bool avoidLights    { true };
    bool avoidMainRoads { true };
    int maxRoutes       { 3 };
};

struct Route
{
    std::string name;
    std::vector<int> path;
    double km         { 0.0 };
    int lights        { 0 };
    double mainRoadKm { 0.0 };
    double cost       { 0.0 };
};

class Router
{
public:
    explicit Router(const Graph &graph);

    int NearestNode(double lat, double lon) const;
    std::vector<Route> FindLoops(int startNode, const RouteOptions &options) const;

private:
    const Graph &graph_;

    bool ShortestPath(int from, int to, const RouteOptions &options, const std::unordered_set<long long> &usedEdges,
        std::vector<int> &path, double &cost) const;
    bool BuildLoop(int startNode, double angleDegrees, double radiusMeters, const RouteOptions &options, Route &route) const;
    void Measure(Route &route) const;
};
