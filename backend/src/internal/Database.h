#pragma once

#include "Types.h"

#include <string>

struct sqlite3;

class Database
{
public:
    explicit Database(const std::string &path);
    ~Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool LoadArea(const std::string &key, Graph &graph);
    void SaveArea(const std::string &key, const Graph &graph);

private:
    sqlite3 *db_ { nullptr };
    void Run(const std::string &sql);
};
