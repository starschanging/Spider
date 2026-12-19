#include "Geo.h"
#include "Osm.h"
#include "Router.h"
#include "Database.h"

#include <cstdio>
#include <iostream>

namespace
{
int failures { 0 };

void Expect(bool condition, const std::string &message)
{
    std::cout << (condition ? "PASS " : "FAIL ") << message << std::endl;
    if (!condition)
        ++failures;
}
}

int main()
{
    const BoundingBox box { 40.74, -74.02, 40.80, -73.95 };
    const Graph graph     { osm::MakeSyntheticGraph(box) };
    const Router router(graph);
    const int start { router.NearestNode(40.77, -73.985) };
    Expect(start >= 0, "finds a start node");

    RouteOptions avoid;
    avoid.targetKm = 8.0;
    avoid.toleranceKm = 0.5;
    const std::vector<Route> avoiding { router.FindLoops(start, avoid) };
    Expect(!avoiding.empty(), "finds loops near 8 km");

    bool allClosed  { true };
    bool allInRange { true };
    for (const Route &route : avoiding)
    {
        allClosed = allClosed && route.path.front() == route.path.back();
        allInRange = allInRange && std::abs(route.km - avoid.targetKm) <= avoid.toleranceKm;
        std::cout << "  " << route.name << " " << route.km << " km, " << route.lights << " lights, "
                  << route.mainRoadKm << " km main road, cost " << route.cost << std::endl;
    }
    Expect(allClosed, "every route starts and ends at the same node");
    Expect(allInRange, "every route is within the distance tolerance");
    for (size_t i { 1 }; i < avoiding.size(); ++i)
    {
        Expect(avoiding[i - 1].cost <= avoiding[i].cost, "routes are sorted by lowest cost first");
    }

    RouteOptions ignore { avoid };
    ignore.avoidLights = false;
    ignore.avoidMainRoads = false;
    const std::vector<Route> ignoring { router.FindLoops(start, ignore) };
    Expect(!ignoring.empty(), "finds loops with the toggles off");
    double avoidLights  { 0.0 };
    double ignoreLights { 0.0 };
    for (const Route &route : avoiding)
    {
        avoidLights += route.lights;
    }
    for (const Route &route : ignoring)
    {
        ignoreLights += route.lights;
    }
    avoidLights /= avoiding.size();
    ignoreLights /= ignoring.size();
    std::cout << "  average lights: avoiding " << avoidLights << ", ignoring " << ignoreLights << std::endl;
    Expect(avoidLights <= ignoreLights, "avoiding lights gives the same or fewer lights");

    const std::string path { "/tmp/rrf_test.db" };
    std::remove(path.c_str());
    {
        Database database(path);
        Graph loaded;
        Expect(!database.LoadArea("test", loaded), "a new area is not in the cache");
        database.SaveArea("test", graph);
    }
    Database reopened(path);
    Graph loaded;
    Expect(reopened.LoadArea("test", loaded), "a saved area loads from the cache");
    Expect(loaded.nodes.size() == graph.nodes.size(), "the cached area has the same nodes");
    size_t savedEdges  { 0 };
    size_t loadedEdges { 0 };
    for (const auto &list : graph.adjacency)
    {
        savedEdges += list.size();
    }
    for (const auto &list : loaded.adjacency)
    {
        loadedEdges += list.size();
    }
    Expect(savedEdges == loadedEdges, "the cached area has the same roads");

    return failures == 0 ? 0 : 1;
}
