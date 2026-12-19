#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct Node
{
    long long id { 0 };
    double lat   { 0.0 };
    double lon   { 0.0 };
    bool isLight { false };
};

struct Edge
{
    int to          { 0 };
    double meters   { 0.0 };
    bool isMainRoad { false };
};

struct BoundingBox
{
    double south { 0.0 };
    double west  { 0.0 };
    double north { 0.0 };
    double east  { 0.0 };
};

struct Graph
{
    std::vector<Node> nodes;
    std::vector<std::vector<Edge>> adjacency;
    std::unordered_map<long long, int> indexById;

    int AddNode(long long id, double lat, double lon, bool isLight);
    void AddUndirectedEdge(int a, int b, double meters, bool isMainRoad);
    Graph LargestComponent() const;
};
