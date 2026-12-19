#include "Database.h"
#include "Geo.h"
#include "Osm.h"
#include "Router.h"
#include "third_party/httplib.h"
#include "third_party/json.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>

using json = nlohmann::json;

namespace
{
constexpr int kPort               { 8080 };
constexpr double kCellDegrees     { 0.02 };
constexpr double kCellMarginKm    { 1.0 };
constexpr double kSmallAreaKm     { 2.0 };
constexpr double kMediumAreaKm    { 4.0 };
constexpr double kLargeAreaKm     { 7.0 };
constexpr double kSmallLoopMaxKm  { 10.0 };
constexpr double kMediumLoopMaxKm { 20.0 };
constexpr double kMinLoopKm       { 1.0 };
constexpr double kMaxLoopKm       { 30.0 };
constexpr double kMinToleranceKm  { 0.1 };
constexpr double kMaxToleranceKm  { 2.0 };
constexpr int kMaxRoutesLimit     { 6 };
constexpr double kMetersPerKm     { 1000.0 };
constexpr double kMaxSnapMeters   { 500.0 };
constexpr int kBadRequest         { 400 };
constexpr int kServerError        { 500 };
constexpr int kBadGateway         { 502 };

std::mutex graphMutex;
std::unordered_map<std::string, std::shared_ptr<Graph>> memoryCache;

void SendError(httplib::Response &response, int status, const std::string &message)
{
    response.status = status;
    response.set_content(json { { "error", message } }.dump(), "application/json");
}

bool ReadNumber(const httplib::Request &request, const char *name, double fallback, double &value, bool required = false)
{
    if (!request.has_param(name))
    {
        value = fallback;
        return !required;
    }
    try
    {
        value = std::stod(request.get_param_value(name));
    }
    catch (const std::exception &)
    {
        return false;
    }
    return true;
}

bool ReadFlag(const httplib::Request &request, const char *name, bool fallback)
{
    if (!request.has_param(name))
        return fallback;
    const std::string text { request.get_param_value(name) };
    return text == "1" || text == "true";
}

BoundingBox AreaFor(double lat, double lon, double loopKm, std::string &key)
{
    double areaKm { kLargeAreaKm };
    if (loopKm <= kSmallLoopMaxKm)
        areaKm = kSmallAreaKm;
    else if (loopKm <= kMediumLoopMaxKm)
        areaKm = kMediumAreaKm;

    const long long latCell { static_cast<long long>(std::floor(lat / kCellDegrees)) };
    const long long lonCell { static_cast<long long>(std::floor(lon / kCellDegrees)) };
    const double centerLat  { (latCell + 0.5) * kCellDegrees };
    const double centerLon  { (lonCell + 0.5) * kCellDegrees };
    const double halfMeters { (areaKm + kCellMarginKm) * kMetersPerKm };
    const double halfLat    { halfMeters / geo::kMetersPerDegreeLat };
    const double halfLon    { halfMeters / (geo::kMetersPerDegreeLat * std::cos(geo::ToRadians(centerLat))) };

    key = "cell_" + std::to_string(latCell) + "_" + std::to_string(lonCell) + "_" + std::to_string(static_cast<int>(areaKm));
    return BoundingBox { centerLat - halfLat, centerLon - halfLon, centerLat + halfLat, centerLon + halfLon };
}

std::shared_ptr<Graph> GetGraph(Database &database, const BoundingBox &box, const std::string &key, bool &fromCache)
{
    std::lock_guard<std::mutex> lock(graphMutex);
    fromCache = true;

    const auto inMemory { memoryCache.find(key) };
    if (inMemory != memoryCache.end())
        return inMemory->second;

    auto graph { std::make_shared<Graph>() };
    if (!database.LoadArea(key, *graph))
    {
        fromCache = false;
        const char *fake { std::getenv("RRF_FAKE_OSM") };
        *graph = (fake != nullptr && std::string(fake) == "1") ? osm::MakeSyntheticGraph(box) : osm::FetchGraph(box);
        database.SaveArea(key, *graph);
    }
    memoryCache[key] = graph;
    return graph;
}

json RouteToJson(const Route &route, const Graph &graph)
{
    json coordinates = json::array();
    for (int node : route.path)
    {
        coordinates.push_back({ graph.nodes[node].lat, graph.nodes[node].lon });
    }
    return json {
        { "name", route.name },
        { "km", std::round(route.km * 100.0) / 100.0 },
        { "lights", route.lights },
        { "mainRoadKm", std::round(route.mainRoadKm * 100.0) / 100.0 },
        { "cost", std::round(route.cost) },
        { "coordinates", coordinates }
    };
}
}

int main()
{
    const char *databasePath { std::getenv("RRF_DB") };
    Database database(databasePath != nullptr ? databasePath : "routes.db");
    httplib::Server server;
    server.set_default_headers({ { "Access-Control-Allow-Origin", "*" } });

    server.Get("/api/health", [](const httplib::Request &, httplib::Response &response)
    {
        response.set_content("{\"ok\":true}", "application/json");
    });

    server.Get("/api/geocode", [](const httplib::Request &request, httplib::Response &response)
    {
        const std::string query { request.get_param_value("q") };
        if (query.empty())
        {
            SendError(response, kBadRequest, "Missing the q parameter");
            return;
        }
        try
        {
            const json found = json::parse(osm::Geocode(query));
            json places = json::array();
            for (const json &place : found)
            {
                places.push_back({ { "name", place.value("display_name", "") },
                    { "lat", std::stod(place.value("lat", "0")) },
                    { "lon", std::stod(place.value("lon", "0")) } });
            }
            response.set_content(places.dump(), "application/json");
        }
        catch (const std::exception &error)
        {
            SendError(response, kBadGateway, error.what());
        }
    });

    server.Get("/api/loops", [&database](const httplib::Request &request, httplib::Response &response)
    {
        double lat       { 0.0 };
        double lon       { 0.0 };
        double km        { 0.0 };
        double tolerance { 0.0 };
        double maxRoutes { 0.0 };
        if (!ReadNumber(request, "lat", 0.0, lat, true) || !ReadNumber(request, "lon", 0.0, lon, true)
            || !ReadNumber(request, "km", 5.0, km) || !ReadNumber(request, "tol", 0.5, tolerance)
            || !ReadNumber(request, "max", 3.0, maxRoutes))
        {
            SendError(response, kBadRequest, "lat and lon are required, and every value must be a number");
            return;
        }
        if (km < kMinLoopKm || km > kMaxLoopKm || tolerance < kMinToleranceKm || tolerance > kMaxToleranceKm)
        {
            SendError(response, kBadRequest, "km must be 1 to 30 and tol must be 0.1 to 2");
            return;
        }

        RouteOptions options;
        options.targetKm = km;
        options.toleranceKm = tolerance;
        options.avoidLights = ReadFlag(request, "avoidLights", true);
        options.avoidMainRoads = ReadFlag(request, "avoidMain", true);
        options.maxRoutes = std::max(1, std::min(kMaxRoutesLimit, static_cast<int>(maxRoutes)));

        try
        {
            std::string key;
            const BoundingBox box              { AreaFor(lat, lon, km, key) };
            bool fromCache                     { false };
            const std::shared_ptr<Graph> graph { GetGraph(database, box, key, fromCache) };
            const Router router(*graph);

            const int start { router.NearestNode(lat, lon) };
            if (start < 0 || geo::DistanceMeters(lat, lon, graph->nodes[start].lat, graph->nodes[start].lon) > kMaxSnapMeters)
            {
                SendError(response, kBadRequest, "No roads were found near that start point");
                return;
            }

            json routes = json::array();
            for (const Route &route : router.FindLoops(start, options))
            {
                routes.push_back(RouteToJson(route, *graph));
            }
            response.set_content(json { { "cached", fromCache },
                { "start", { graph->nodes[start].lat, graph->nodes[start].lon } },
                { "routes", routes } }.dump(), "application/json");
        }
        catch (const std::exception &error)
        {
            SendError(response, kBadGateway, error.what());
        }
    });

    std::cout << "Run Route Finder backend on http://localhost:" << kPort << std::endl;
    server.listen("0.0.0.0", kPort);
    return 0;
}
