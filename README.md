# Run Route Finder

A web app that finds **loop running routes** from where you are. You pick a distance, and it
avoids traffic lights and main roads, so the best route to *run* comes first, not the shortest.

- **Frontend:** React (Vite) + Leaflet map with OpenStreetMap tiles
- **Backend:** C++17 HTTP server (cpp-httplib) with the routing algorithm
- **Database:** SQLite, which caches downloaded map areas
- **Map data:** OpenStreetMap: the Overpass API for roads, Nominatim for address search

## Run it

You need `g++` (C++17), the SQLite and OpenSSL development libraries, and Node 18+.

```bash
# macOS:          brew install sqlite openssl
# Ubuntu/Debian:  sudo apt install g++ make libsqlite3-dev libssl-dev

# 1. Backend (http://localhost:8080)
cd backend
make            # builds ./server
make test       # runs the algorithm and cache tests
./server

# 2. Frontend (http://localhost:5173), in a second terminal
cd frontend
npm install
npm run dev
```

On macOS the Makefile finds Homebrew's OpenSSL and links the CoreFoundation and Security
frameworks by itself, so plain `make` works.

Settings (environment variables for `./server`):

| Variable | What it does |
|---|---|
| `RRF_DB=path.db` | Where the SQLite cache lives (default `routes.db`) |
| `RRF_FAKE_OSM=1` | Uses a made-up street grid instead of OpenStreetMap, for offline demos |

The first request in a new area downloads its roads from OpenStreetMap (about 20 to 60 seconds).
After that the area comes from SQLite in under a second.

### Demo without the internet's map servers

The public Overpass servers are sometimes down or overloaded. `backend/demo.db` already has two
areas cached: around Hunter College (Manhattan) and Castleton Corners (Staten Island). To use it:

```bash
cd backend
cp demo.db routes.db
./server
```

Loops up to 10 km starting in either area then load from SQLite with no download.

## How it works

1. **Start point:** the app asks to share your location. If you say no, you can type an address
   (Nominatim) or click the map. "Generate loops" stays off until a start point is chosen.
2. **Map data:** the backend downloads every walkable road around the start from Overpass and builds
   a graph. Intersections are nodes and road segments are edges. A node is a traffic light when
   OSM tags it `highway=traffic_signals`, or when it is a crosswalk tagged `crossing=traffic_signals`.
   A road is a main road when it is `primary`, `secondary` or `trunk`.
3. **Cache:** the graph is saved to SQLite in the `areas`, `nodes` and `edges` tables, keyed by a
   grid cell, and reused for 30 days.
4. **Cost:** each step costs its length in meters. With the toggles on, a traffic light adds
   250 m and a main road costs 4× its length. A street the loop already used costs 3×, so loops
   don't double back.
5. **Loops:** for each try, three waypoints are put on a circle that passes through the start. Dijkstra
   finds the cheapest path start → 1 → 2 → 3 → start. The circle is resized until the loop lands within
   the distance tolerance. Fourteen directions are tried, loops that mostly overlap are dropped, and
   the rest are returned **lowest cost first**.

## API

| Endpoint | Parameters | Returns |
|---|---|---|
| `GET /api/loops` | `lat`, `lon`, `km` (1–30), `tol` (km), `max`, `avoidLights` (0/1), `avoidMain` (0/1) | `{ cached, start, routes: [{ name, km, lights, mainRoadKm, cost, coordinates }] }` |
| `GET /api/geocode` | `q` | `[{ name, lat, lon }]` |
| `GET /api/health` | | `{ ok: true }` |

## Project layout

```
backend/
  src/Main.cpp                HTTP endpoints and the area cache
  src/core/Router.cpp         cost function, Dijkstra, loop search
  src/core/Osm.cpp            Overpass and Nominatim requests, OSM tags to graph
  src/core/Database.cpp       SQLite cache
  src/core/Graph.cpp          graph, largest connected part
  src/internal/*.h            Types, Router, Osm, Database headers
  src/utilities/Geo.h         distance and bearing math
  tests/RouterTest.cpp        algorithm and cache tests
  third_party/                cpp-httplib, nlohmann/json (single headers)
  demo.db                     cached map areas for offline demos
frontend/
  src/App.jsx                 app state and screen switching
  src/LocationPrompt.jsx      "Share your location" pop-up
  src/MapView.jsx             Leaflet map, routes, click to pick a start
  src/screens/                Plan, Results, Route details, Preferences, Saved
```

Map data © OpenStreetMap contributors (ODbL). Please keep request volume low on the public
Overpass and Nominatim servers. The backend sends a User-Agent and caches every area.
