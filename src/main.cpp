#include <iostream>

#include "database/database.h"
#include "server/http_server.h"

int main()
{
    Database database;

    const std::string configFile =
    "/home/usernamekiran/.config/cronvian/database.cnf";

    if (!database.connect(configFile))
    {
        std::cerr << "Database connection failed: "
        << database.getError() << '\n';
        return 1;
    }

    std::cout << "Database connected successfully.\n";

    HttpServer server(database);

    std::cout << "Starting Cronvian HTTP server at "
    << "http://127.0.0.1:8080\n";

    if (!server.listen("127.0.0.1", 8080))
    {
        std::cerr << "HTTP server failed to start.\n";
        return 1;
    }

    return 0;
}
