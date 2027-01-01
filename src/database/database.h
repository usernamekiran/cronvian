#ifndef CRONVIAN_DATABASE_H
#define CRONVIAN_DATABASE_H

#include <mysql.h>
#include <string>

class Database
{
public:
    Database() = default;
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool connect(const std::string& configFile);

    bool beginTransaction();
    bool commit();
    bool rollback();

    void disconnect();

    bool isConnected() const;
    bool isTransactionActive() const;

    std::string getError() const;

    MYSQL* getConnection() const;

private:
    MYSQL* connection = nullptr;
    std::string error;
    bool transactionActive = false;
};

#endif
