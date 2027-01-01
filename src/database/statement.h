#ifndef CRONVIAN_STATEMENT_H
#define CRONVIAN_STATEMENT_H

#include <mysql.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Statement
{
public:
    using Row = std::vector<std::optional<std::string>>;
    using Rows = std::vector<Row>;

    explicit Statement(MYSQL* connection);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    bool prepare(const std::string& query);

    bool bindInt64(std::size_t index, std::int64_t value);
    bool bindString(std::size_t index, const std::string& value);

    bool execute();
    std::uint64_t getInsertId() const;
    std::uint64_t getAffectedRows() const;
    bool fetchRows(Rows& rows);

    std::string getError() const;

    unsigned int getErrorCode() const;

private:
    struct Parameter
    {
        enum class Type
        {
            Integer,
            String
        };

        Type type;
        std::int64_t integerValue = 0;
        std::string stringValue;
        bool bound = false;
    };

    MYSQL_STMT* statement = nullptr;
    std::string error;
    std::vector<Parameter> parameters;
};

#endif
