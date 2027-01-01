#ifndef CRONVIAN_HTTP_SERVER_H
#define CRONVIAN_HTTP_SERVER_H

#include "../database/database.h"
#include "../database/category_repository.h"

#include <httplib.h>

#include <string>

class HttpServer
{
public:
    explicit HttpServer(Database& database);

    bool listen(const std::string& host, int port);
    void stop();

private:
    Database& database;
    CategoryRepository categories;
    httplib::Server server;

    void registerRoutes();
};

#endif
