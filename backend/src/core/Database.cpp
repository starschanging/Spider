#include "Database.h"

#include <sqlite3.h>

#include <ctime>
#include <stdexcept>

namespace
{
constexpr long long kCacheLifetimeSeconds { 30LL * 24 * 60 * 60 };

void Check(int code, sqlite3 *db_)
{
    if (code != SQLITE_OK && code != SQLITE_DONE && code != SQLITE_ROW)
        throw std::runtime_error(std::string("SQLite error: ") + sqlite3_errmsg(db_));
}

class Statement
{
public:
    Statement(sqlite3 *database, const char *sql) : db_ { database }
    {
        Check(sqlite3_prepare_v2(db_, sql, -1, &statement_, nullptr), db_);
    }
    ~Statement()
    {
        sqlite3_finalize(statement_);
    }
    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    sqlite3_stmt *Get()
    {
        return statement_;
    }
    void Step()
    {
        Check(sqlite3_step(statement_), db_);
    }

private:
    sqlite3 *db_             { nullptr };
    sqlite3_stmt *statement_ { nullptr };
};
}

Database::Database(const std::string &path)
{
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK)
        throw std::runtime_error("Could not open the database " + path);
    Run("CREATE TABLE IF NOT EXISTS areas (key TEXT PRIMARY KEY, fetched_at INTEGER NOT NULL)");
    Run("CREATE TABLE IF NOT EXISTS nodes (area TEXT NOT NULL, id INTEGER NOT NULL, lat REAL NOT NULL, lon REAL NOT NULL, is_light INTEGER NOT NULL)");
    Run("CREATE TABLE IF NOT EXISTS edges (area TEXT NOT NULL, a INTEGER NOT NULL, b INTEGER NOT NULL, meters REAL NOT NULL, is_main INTEGER NOT NULL)");
    Run("CREATE INDEX IF NOT EXISTS nodes_area ON nodes (area)");
    Run("CREATE INDEX IF NOT EXISTS edges_area ON edges (area)");
}

Database::~Database()
{
    sqlite3_close(db_);
}

void Database::Run(const std::string &sql)
{
    char *message { nullptr };
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &message) != SQLITE_OK)
    {
        const std::string text { message ? message : "unknown error" };
        sqlite3_free(message);
        throw std::runtime_error("SQLite error: " + text);
    }
}

bool Database::LoadArea(const std::string &key, Graph &graph)
{
    Statement lookup(db_, "SELECT fetched_at FROM areas WHERE key = ?");
    sqlite3_bind_text(lookup.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(lookup.Get()) != SQLITE_ROW)
        return false;
    const long long fetchedAt { sqlite3_column_int64(lookup.Get(), 0) };
    if (std::time(nullptr) - fetchedAt > kCacheLifetimeSeconds)
        return false;

    Graph loaded;
    Statement nodeQuery(db_, "SELECT id, lat, lon, is_light FROM nodes WHERE area = ?");
    sqlite3_bind_text(nodeQuery.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(nodeQuery.Get()) == SQLITE_ROW)
    {
        loaded.AddNode(sqlite3_column_int64(nodeQuery.Get(), 0),
            sqlite3_column_double(nodeQuery.Get(), 1),
            sqlite3_column_double(nodeQuery.Get(), 2),
            sqlite3_column_int(nodeQuery.Get(), 3) != 0);
    }

    Statement edgeQuery(db_, "SELECT a, b, meters, is_main FROM edges WHERE area = ?");
    sqlite3_bind_text(edgeQuery.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(edgeQuery.Get()) == SQLITE_ROW)
    {
        const auto a { loaded.indexById.find(sqlite3_column_int64(edgeQuery.Get(), 0)) };
        const auto b { loaded.indexById.find(sqlite3_column_int64(edgeQuery.Get(), 1)) };
        if (a == loaded.indexById.end() || b == loaded.indexById.end())
            continue;
        loaded.AddUndirectedEdge(a->second, b->second, sqlite3_column_double(edgeQuery.Get(), 2),
            sqlite3_column_int(edgeQuery.Get(), 3) != 0);
    }
    graph = std::move(loaded);
    return !graph.nodes.empty();
}

void Database::SaveArea(const std::string &key, const Graph &graph)
{
    Run("BEGIN");
    try
    {
        Statement clearNodes(db_, "DELETE FROM nodes WHERE area = ?");
        sqlite3_bind_text(clearNodes.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
        clearNodes.Step();
        Statement clearEdges(db_, "DELETE FROM edges WHERE area = ?");
        sqlite3_bind_text(clearEdges.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
        clearEdges.Step();

        Statement insertNode(db_, "INSERT INTO nodes (area, id, lat, lon, is_light) VALUES (?, ?, ?, ?, ?)");
        for (const Node &node : graph.nodes)
        {
            sqlite3_reset(insertNode.Get());
            sqlite3_bind_text(insertNode.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(insertNode.Get(), 2, node.id);
            sqlite3_bind_double(insertNode.Get(), 3, node.lat);
            sqlite3_bind_double(insertNode.Get(), 4, node.lon);
            sqlite3_bind_int(insertNode.Get(), 5, node.isLight ? 1 : 0);
            insertNode.Step();
        }

        Statement insertEdge(db_, "INSERT INTO edges (area, a, b, meters, is_main) VALUES (?, ?, ?, ?, ?)");
        for (size_t from { 0 }; from < graph.adjacency.size(); ++from)
        {
            for (const Edge &edge : graph.adjacency[from])
            {
                if (static_cast<int>(from) > edge.to)
                    continue;
                sqlite3_reset(insertEdge.Get());
                sqlite3_bind_text(insertEdge.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int64(insertEdge.Get(), 2, graph.nodes[from].id);
                sqlite3_bind_int64(insertEdge.Get(), 3, graph.nodes[edge.to].id);
                sqlite3_bind_double(insertEdge.Get(), 4, edge.meters);
                sqlite3_bind_int(insertEdge.Get(), 5, edge.isMainRoad ? 1 : 0);
                insertEdge.Step();
            }
        }

        Statement markArea(db_, "INSERT OR REPLACE INTO areas (key, fetched_at) VALUES (?, ?)");
        sqlite3_bind_text(markArea.Get(), 1, key.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(markArea.Get(), 2, std::time(nullptr));
        markArea.Step();
        Run("COMMIT");
    }
    catch (...)
    {
        Run("ROLLBACK");
        throw;
    }
}
