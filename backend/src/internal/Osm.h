#pragma once

#include "Types.h"

namespace osm
{
Graph FetchGraph(const BoundingBox &box);

Graph MakeSyntheticGraph(const BoundingBox &box);

std::string Geocode(const std::string &query);
}
