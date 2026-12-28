#include <cstdlib>
#include <iostream>
#include <mysql.h>

int main()
{
    const char* password = std::getenv("DAYBOOK_DB_PASSWORD");

    if (password == nullptr)
    {
        std::cerr << "DAYBOOK_DB_PASSWORD is not set.\n";
        return 1;
    }

    MYSQL* connection = mysql_init(nullptr);

    if (connection == nullptr)
    {
        std::cerr << "Failed to initialise MariaDB client.\n";
        return 1;
    }

    if (mysql_real_connect(
        connection,
        "localhost",
        "daybook",
        password,
        "daybook",
        3306,
        nullptr,
        0
    ) == nullptr)
    {
        std::cerr << "Database connection failed: "
        << mysql_error(connection) << '\n';

        mysql_close(connection);
        return 1;
    }

    std::cout << "Connected to MariaDB successfully.\n";
    std::cout << "Server version: "
    << mysql_get_server_info(connection) << '\n';

    mysql_close(connection);

    return 0;
}
