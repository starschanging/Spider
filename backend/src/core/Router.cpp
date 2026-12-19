#include "Router.h"

#include "Geo.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace
{
constexpr double kMetersPerKm           { 1000.0 };
constexpr double kLightPenaltyMeters    { 250.0 };
constexpr double kMainRoadMultiplier    { 4.0 };
constexpr double kRepeatMultiplier      { 3.0 };
constexpr int kAttempts                 { 14 };
constexpr int kCalibrationPasses        { 3 };
constexpr int kWaypointCount            { 3 };
constexpr double kGoldenAngleDegrees    { 137.5 };
constexpr double kSquarePerimeterFactor { 5.657 };
constexpr double kDetourGuess           { 1.3 };
constexpr double kSimilarRouteOverlap   { 0.7 };
constexpr double kQuarterTurnDegrees    { 90.0 };
constexpr double kHalfTurnDegrees       { 180.0 };
constexpr double kCompassStepDegrees    { 45.0 };
const char *const kCompassNames[] { "North", "Northeast", "East", "Southeast", "South", "Southwest", "West", "Northwest" };
constexpr int kCompassCount { 8 };

long long EdgeKey(int a, int b)
{
    const long long low  { std::min(a, b) };
    const long long high { std::max(a, b) };
    return (low << 32) | high;
}

double Overlap(const std::vector<int> &first, const std::vector<int> &second)
{
    const std::unordered_set<int> firstSet(first.begin(), first.end());
    const std::unordered_set<int> secondSet(second.begin(), second.end());
    int shared { 0 };
    for (int node : firstSet)
    {
        shared += static_cast<int>(secondSet.count(node));
    }
    const size_t smaller { std::min(firstSet.size(), secondSet.size()) };
    return smaller == 0 ? 0.0 : static_cast<double>(shared) / static_cast<double>(smaller);
}
}

Router::Router(const Graph &graphToUse) : graph_ { graphToUse }
{
}

int Router::NearestNode(double lat, double lon) const
{
    int best            { -1 };
    double bestDistance { std::numeric_limits<double>::max() };
    for (size_t i { 0 }; i < graph_.nodes.size(); ++i)
    {
        const double distance { geo::DistanceMeters(lat, lon, graph_.nodes[i].lat, graph_.nodes[i].lon) };
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = static_cast<int>(i);
        }
    }
    return best;
}

bool Router::ShortestPath(int from, int to, const RouteOptions &options, const std::unordered_set<long long> &usedEdges,
    std::vector<int> &path, double &cost) const
{
    const int count { static_cast<int>(graph_.nodes.size()) };
    std::vector<double> best(count, std::numeric_limits<double>::max());
    std::vector<int> previous(count, -1);
    using Entry = std::pair<double, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;

    best[from] = 0.0;
    queue.push({ 0.0, from });
    while (!queue.empty())
    {
        const Entry top { queue.top() };
        queue.pop();
        const int current { top.second };
        if (top.first > best[current])
            continue;
        if (current == to)
            break;
        for (const Edge &edge : graph_.adjacency[current])
        {
            double step { edge.meters };
            if (options.avoidMainRoads && edge.isMainRoad)
                step *= kMainRoadMultiplier;
            if (usedEdges.count(EdgeKey(current, edge.to)) > 0)
                step *= kRepeatMultiplier;
            if (options.avoidLights && graph_.nodes[edge.to].isLight)
                step += kLightPenaltyMeters;
            const double total { best[current] + step };
            if (total < best[edge.to])
            {
                best[edge.to] = total;
                previous[edge.to] = current;
                queue.push({ total, edge.to });
            }
        }
    }

    if (best[to] == std::numeric_limits<double>::max())
        return false;
    path.clear();
    for (int node { to }; node != -1; node = previous[node])
    {
        path.push_back(node);
    }
    std::reverse(path.begin(), path.end());
    cost = best[to];
    return true;
}

bool Router::BuildLoop(int startNode, double angleDegrees, double radiusMeters, const RouteOptions &options, Route &route) const
{
    const Node &start { graph_.nodes[startNode] };

    double centerLat { 0.0 };
    double centerLon { 0.0 };
    geo::Destination(start.lat, start.lon, angleDegrees, radiusMeters, centerLat, centerLon);
    const double backAngle { std::fmod(angleDegrees + kHalfTurnDegrees, geo::kDegreesInTurn) };

    std::vector<int> stops { startNode };
    for (int i { 1 }; i <= kWaypointCount; ++i)
    {
        double lat { 0.0 };
        double lon { 0.0 };
        geo::Destination(centerLat, centerLon, backAngle + i * kQuarterTurnDegrees, radiusMeters, lat, lon);
        const int node { NearestNode(lat, lon) };
        if (node < 0 || std::find(stops.begin(), stops.end(), node) != stops.end())
            return false;
        stops.push_back(node);
    }
    stops.push_back(startNode);

    std::unordered_set<long long> usedEdges;
    route.path.clear();
    route.cost = 0.0;
    for (size_t leg { 1 }; leg < stops.size(); ++leg)
    {
        std::vector<int> part;
        double partCost { 0.0 };
        if (!ShortestPath(stops[leg - 1], stops[leg], options, usedEdges, part, partCost))
            return false;
        for (size_t i { 1 }; i < part.size(); ++i)
        {
            usedEdges.insert(EdgeKey(part[i - 1], part[i]));
        }
        route.path.insert(route.path.end(), route.path.empty() ? part.begin() : part.begin() + 1, part.end());
        route.cost += partCost;
    }
    Measure(route);

    const double bearing { geo::BearingDegrees(start.lat, start.lon, centerLat, centerLon) };
    const int compass    { static_cast<int>(std::lround(bearing / kCompassStepDegrees)) % kCompassCount };
    route.name = std::string(kCompassNames[compass]) + " loop";
    return true;
}

void Router::Measure(Route &route) const
{
    double meters     { 0.0 };
    double mainMeters { 0.0 };
    int lights        { 0 };
    for (size_t i { 1 }; i < route.path.size(); ++i)
    {
        const int from       { route.path[i - 1] };
        const int to         { route.path[i] };
        const Edge *shortest { nullptr };
        for (const Edge &edge : graph_.adjacency[from])
        {
            if (edge.to == to && (shortest == nullptr || edge.meters < shortest->meters))
                shortest = &edge;
        }
        if (shortest == nullptr)
            continue;
        meters += shortest->meters;
        if (shortest->isMainRoad)
            mainMeters += shortest->meters;
        if (graph_.nodes[to].isLight && to != route.path.front())
            ++lights;
    }
    route.km = meters / kMetersPerKm;
    route.mainRoadKm = mainMeters / kMetersPerKm;
    route.lights = lights;
}

std::vector<Route> Router::FindLoops(int startNode, const RouteOptions &options) const
{
    const double targetMeters    { options.targetKm * kMetersPerKm };
    const double toleranceMeters { options.toleranceKm * kMetersPerKm };
    std::vector<Route> candidates;

    for (int attempt { 0 }; attempt < kAttempts; ++attempt)
    {
        const double angle { std::fmod(attempt * kGoldenAngleDegrees, geo::kDegreesInTurn) };
        double radius      { targetMeters / (kSquarePerimeterFactor * kDetourGuess) };

        for (int pass { 0 }; pass < kCalibrationPasses; ++pass)
        {
            Route route;
            if (!BuildLoop(startNode, angle, radius, options, route))
                break;
            const double meters { route.km * kMetersPerKm };
            if (std::fabs(meters - targetMeters) <= toleranceMeters)
            {
                candidates.push_back(route);
                break;
            }
            radius *= targetMeters / meters;
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const Route &a, const Route &b)
    {
        return a.cost < b.cost;
    });
    std::vector<Route> chosen;
    for (const Route &candidate : candidates)
    {
        bool similar { false };
        for (const Route &kept : chosen)
        {
            if (Overlap(candidate.path, kept.path) > kSimilarRouteOverlap)
            {
                similar = true;
                break;
            }
        }
        if (!similar)
            chosen.push_back(candidate);
        if (static_cast<int>(chosen.size()) >= options.maxRoutes)
            break;
    }

    for (size_t i { 0 }; i < chosen.size(); ++i)
    {
        int sameName { 0 };
        for (size_t j { 0 }; j < i; ++j)
        {
            sameName += chosen[j].name.rfind(chosen[i].name, 0) == 0 ? 1 : 0;
        }
        if (sameName > 0)
            chosen[i].name += " " + std::to_string(sameName + 1);
    }
    return chosen;
}
