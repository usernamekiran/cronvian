#include <iostream>
#include <mysql.h>

int main()
{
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
        nullptr,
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
