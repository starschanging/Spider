#include "Types.h"

#include <queue>

int Graph::AddNode(long long id, double lat, double lon, bool isLight)
{
    const auto found { indexById.find(id) };
    if (found != indexById.end())
        return found->second;
    const int index { static_cast<int>(nodes.size()) };
    Node node;
    node.id = id;
    node.lat = lat;
    node.lon = lon;
    node.isLight = isLight;
    nodes.push_back(node);
    adjacency.emplace_back();
    indexById[id] = index;
    return index;
}

void Graph::AddUndirectedEdge(int a, int b, double meters, bool isMainRoad)
{
    if (a == b)
        return;
    adjacency[a].push_back(Edge { b, meters, isMainRoad });
    adjacency[b].push_back(Edge { a, meters, isMainRoad });
}

Graph Graph::LargestComponent() const
{
    const int count { static_cast<int>(nodes.size()) };
    std::vector<int> component(count, -1);
    int bestComponent  { -1 };
    int bestSize       { 0 };
    int componentCount { 0 };

    for (int start { 0 }; start < count; ++start)
    {
        if (component[start] != -1)
            continue;
        int size { 0 };
        std::queue<int> pending;
        pending.push(start);
        component[start] = componentCount;
        while (!pending.empty())
        {
            const int current { pending.front() };
            pending.pop();
            ++size;
            for (const Edge &edge : adjacency[current])
            {
                if (component[edge.to] == -1)
                {
                    component[edge.to] = componentCount;
                    pending.push(edge.to);
                }
            }
        }
        if (size > bestSize)
        {
            bestSize = size;
            bestComponent = componentCount;
        }
        ++componentCount;
    }

    Graph result;
    std::vector<int> newIndex(count, -1);
    for (int i { 0 }; i < count; ++i)
    {
        if (component[i] == bestComponent)
            newIndex[i] = result.AddNode(nodes[i].id, nodes[i].lat, nodes[i].lon, nodes[i].isLight);
    }
    for (int i { 0 }; i < count; ++i)
    {
        if (newIndex[i] == -1)
            continue;
        for (const Edge &edge : adjacency[i])
        {
            result.adjacency[newIndex[i]].push_back(Edge { newIndex[edge.to], edge.meters, edge.isMainRoad });
        }
    }
    return result;
}
