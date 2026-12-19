#include "Osm.h"

#include "Geo.h"
#include "third_party/httplib.h"
#include "third_party/json.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <vector>

using json = nlohmann::json;

namespace
{
const std::vector<std::string> kOverpassHosts { "overpass-api.de", "overpass.kumi.systems", "overpass.private.coffee" };
constexpr const char *kOverpassPath  { "/api/interpreter" };
constexpr const char *kNominatimHost { "nominatim.openstreetmap.org" };
constexpr const char *kUserAgent     { "RunRouteFinder/1.0 (class project)" };
constexpr int kConnectTimeoutSeconds { 15 };
constexpr int kReadTimeoutSeconds    { 120 };
constexpr int kCoordinateDigits      { 6 };
constexpr size_t kPreviewCharacters  { 300 };
constexpr int kRounds                { 2 };
constexpr int kRetryWaitSeconds      { 5 };

constexpr const char *kExcludedHighways { "motorway|motorway_link|trunk_link|primary_link|secondary_link|tertiary_link|construction|proposed|raceway|bus_guideway|elevator|corridor|steps" };

const std::set<std::string> kMainRoadTypes { "primary", "secondary", "trunk" };

std::string BuildQuery(const BoundingBox &box)
{
    std::ostringstream box_text;
    box_text << std::fixed << std::setprecision(kCoordinateDigits)
             << box.south << "," << box.west << "," << box.north << "," << box.east;

    std::ostringstream query;
    query << "[out:json][timeout:90];"
          << "(way[\"highway\"][\"highway\"!~\"" << kExcludedHighways << "\"]"
          << "[\"access\"!~\"private|no\"][\"foot\"!=\"no\"](" << box_text.str() << ");>;);"
          << "out body;";
    return query.str();
}

struct RawNode
{
    double lat   { 0.0 };
    double lon   { 0.0 };
    bool isLight { false };
};

std::string ErrorFromReply(const json &document, const std::string &body)
{
    if (!document.is_discarded() && document.contains("remark"))
        return document["remark"].get<std::string>();

    const std::string marker { "Error</strong>:" };
    const size_t start       { body.find(marker) };
    if (start == std::string::npos)
        return "no map data";

    const size_t textStart { start + marker.size() };
    const size_t textEnd   { body.find('<', textStart) };
    std::string message    { body.substr(textStart, textEnd - textStart) };
    message.erase(0, message.find_first_not_of(' '));
    return "an error: " + message;
}
}

namespace osm
{
Graph FetchGraph(const BoundingBox &box)
{
    httplib::Headers headers { { "User-Agent", kUserAgent } };
    httplib::Params params   { { "data", BuildQuery(box) } };
    std::string lastError    { "Could not reach any Overpass API server" };
    json document = json::object();
    bool found { false };

    for (int round { 0 }; round < kRounds && !found; ++round)
    {
        if (round > 0)
        {
            std::cerr << "All servers failed. Trying again in " << kRetryWaitSeconds << " seconds ..." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(kRetryWaitSeconds));
        }
        for (const std::string &host : kOverpassHosts)
        {
            std::cerr << "Downloading roads from " << host << " ..." << std::endl;
            httplib::SSLClient client(host);
            client.set_connection_timeout(kConnectTimeoutSeconds, 0);
            client.set_read_timeout(kReadTimeoutSeconds, 0);
            client.set_follow_location(true);
            const auto response { client.Post(kOverpassPath, headers, params) };
            if (!response)
            {
                lastError = "Could not reach " + host + " (" + httplib::to_string(response.error()) + ")";
                std::cerr << "  " << lastError << std::endl;
                continue;
            }
            if (response->status != httplib::StatusCode::OK_200)
            {
                lastError = host + " returned status " + std::to_string(response->status);
                std::cerr << "  " << lastError << std::endl;
                continue;
            }

            document = json::parse(response->body, nullptr, false);
            const bool hasElements { !document.is_discarded() && document.contains("elements") && !document["elements"].empty() };
            if (!hasElements)
            {
                const std::string remark { ErrorFromReply(document, response->body) };
                lastError = host + " sent " + remark;
                std::cerr << "  " << lastError << std::endl;
                if (remark == "no map data")
                    std::cerr << "  First part of the reply:\n  " << response->body.substr(0, kPreviewCharacters) << std::endl;
                continue;
            }
            std::cerr << "  Got " << document["elements"].size() << " map elements from " << host << std::endl;
            found = true;
            break;
        }
    }
    if (!found)
        throw std::runtime_error(lastError);

    std::unordered_map<long long, RawNode> rawNodes;
    for (const json &element : document["elements"])
    {
        if (element.value("type", "") != "node")
            continue;
        RawNode raw;
        raw.lat = element.value("lat", 0.0);
        raw.lon = element.value("lon", 0.0);
        if (element.contains("tags"))
        {
            const json &tags          { element["tags"] };
            const std::string highway { tags.value("highway", "") };
            const bool signalCrossing { tags.value("crossing", "") == "traffic_signals"
                || tags.value("crossing:signals", "") == "yes" };
            raw.isLight = highway == "traffic_signals" || signalCrossing;
        }
        rawNodes[element.value("id", 0LL)] = raw;
    }

    Graph graph;
    for (const json &element : document["elements"])
    {
        if (element.value("type", "") != "way" || !element.contains("nodes") || !element.contains("tags"))
            continue;
        const bool isMainRoad { kMainRoadTypes.count(element["tags"].value("highway", "")) > 0 };
        const json &wayNodes  { element["nodes"] };

        for (size_t i { 1 }; i < wayNodes.size(); ++i)
        {
            const auto first  { rawNodes.find(wayNodes[i - 1].get<long long>()) };
            const auto second { rawNodes.find(wayNodes[i].get<long long>()) };
            if (first == rawNodes.end() || second == rawNodes.end())
                continue;
            const int a { graph.AddNode(wayNodes[i - 1].get<long long>(), first->second.lat, first->second.lon, first->second.isLight) };
            const int b { graph.AddNode(wayNodes[i].get<long long>(), second->second.lat, second->second.lon, second->second.isLight) };
            const double meters { geo::DistanceMeters(first->second.lat, first->second.lon, second->second.lat, second->second.lon) };
            graph.AddUndirectedEdge(a, b, meters, isMainRoad);
        }
    }
    return graph.LargestComponent();
}

Graph MakeSyntheticGraph(const BoundingBox &box)
{
    constexpr double kSpacingDegrees { 0.0012 };
    constexpr int kMainRowEvery      { 7 };
    constexpr int kMainRowOffset     { 3 };
    constexpr int kMainColumnEvery   { 9 };
    constexpr int kMainColumnOffset  { 4 };
    constexpr int kLightEvery        { 4 };
    constexpr long long kIdStride    { 100000 };

    const double centerLat  { (box.south + box.north) / 2.0 };
    const double lonSpacing { kSpacingDegrees / std::cos(geo::ToRadians(centerLat)) };
    const int rows          { static_cast<int>((box.north - box.south) / kSpacingDegrees) };
    const int columns       { static_cast<int>((box.east - box.west) / lonSpacing) };

    Graph graph;
    for (int row { 0 }; row < rows; ++row)
    {
        for (int column { 0 }; column < columns; ++column)
        {
            const double lat        { box.south + row * kSpacingDegrees };
            const double lon        { box.west + column * lonSpacing };
            const bool isMainRow    { row % kMainRowEvery == kMainRowOffset };
            const bool isMainColumn { column % kMainColumnEvery == kMainColumnOffset };
            const bool isLight      { (isMainRow || isMainColumn) && (row + column) % kLightEvery == 0 };
            const int here          { graph.AddNode(row * kIdStride + column, lat, lon, isLight) };

            if (column > 0)
            {
                const int left { graph.AddNode(row * kIdStride + column - 1, 0.0, 0.0, false) };
                graph.AddUndirectedEdge(here, left, geo::DistanceMeters(lat, lon, lat, lon - lonSpacing), isMainRow);
            }
            if (row > 0)
            {
                const int below { graph.AddNode((row - 1) * kIdStride + column, 0.0, 0.0, false) };
                graph.AddUndirectedEdge(here, below, geo::DistanceMeters(lat, lon, lat - kSpacingDegrees, lon), isMainColumn);
            }
        }
    }
    return graph;
}

std::string Geocode(const std::string &query)
{
    httplib::SSLClient client(kNominatimHost);
    client.set_connection_timeout(kConnectTimeoutSeconds, 0);
    client.set_read_timeout(kConnectTimeoutSeconds, 0);
    client.set_follow_location(true);

    httplib::Headers headers { { "User-Agent", kUserAgent } };
    httplib::Params params   { { "q", query }, { "format", "jsonv2" }, { "limit", "5" } };
    const std::string path   { httplib::append_query_params("/search", params) };
    const auto response      { client.Get(path, headers) };

    if (!response || response->status != httplib::StatusCode::OK_200)
        throw std::runtime_error("Could not search that address");
    return response->body;
}
}
