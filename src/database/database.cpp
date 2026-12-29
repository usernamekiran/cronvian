#include "database.h"

Database::~Database()
{
    disconnect();
}

bool Database::connect(const std::string& configFile)
{
    disconnect();

    connection = mysql_init(nullptr);

    if (connection == nullptr)
    {
        error = "Failed to initialise MariaDB client.";
        return false;
    }

    if (mysql_options(
        connection,
        MYSQL_READ_DEFAULT_FILE,
        configFile.c_str()
    ) != 0)
    {
        error = mysql_error(connection);
        mysql_close(connection);
        connection = nullptr;
        return false;
    }

    if (mysql_options(
        connection,
        MYSQL_READ_DEFAULT_GROUP,
        "daybook"
    ) != 0)
    {
        error = mysql_error(connection);
        mysql_close(connection);
        connection = nullptr;
        return false;
    }

    if (mysql_real_connect(
        connection,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        0,
        nullptr,
        0
    ) == nullptr)
    {
        error = mysql_error(connection);
        mysql_close(connection);
        connection = nullptr;
        return false;
    }

    error.clear();
    return true;
}

bool Database::beginTransaction()
{
    if (!connection)
    {
        error = "Database is not connected.";
        return false;
    }

    if (transactionActive)
    {
        error = "A transaction is already active.";
        return false;
    }

    if (mysql_autocommit(connection, 0) != 0)
    {
        error = mysql_error(connection);
        return false;
    }

    transactionActive = true;
    error.clear();

    return true;
}

bool Database::commit()
{
    if (!connection)
    {
        error = "Database is not connected.";
        return false;
    }

    if (!transactionActive)
    {
        error = "No active transaction.";
        return false;
    }

    if (mysql_commit(connection) != 0)
    {
        error = mysql_error(connection);
        return false;
    }

    if (mysql_autocommit(connection, 1) != 0)
    {
        error = mysql_error(connection);
        return false;
    }

    transactionActive = false;
    error.clear();

    return true;
}

bool Database::rollback()
{
    if (!connection)
    {
        error = "Database is not connected.";
        return false;
    }

    if (!transactionActive)
    {
        error = "No active transaction.";
        return false;
    }

    if (mysql_rollback(connection) != 0)
    {
        error = mysql_error(connection);
        return false;
    }

    if (mysql_autocommit(connection, 1) != 0)
    {
        error = mysql_error(connection);
        return false;
    }

    transactionActive = false;
    error.clear();

    return true;
}

bool Database::isTransactionActive() const
{
    return transactionActive;
}

void Database::disconnect()
{
    if (connection != nullptr)
    {
        mysql_close(connection);
        connection = nullptr;
    }

    transactionActive = false;
}

bool Database::isConnected() const
{
    return connection != nullptr;
}

std::string Database::getError() const
{
    return error;
}

MYSQL* Database::getConnection() const
{
    return connection;
}
