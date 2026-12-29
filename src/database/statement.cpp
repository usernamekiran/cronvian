#include "statement.h"

Statement::Statement(MYSQL* connection)
{
    if (connection == nullptr)
    {
        error = "Invalid database connection.";
        return;
    }

    statement = mysql_stmt_init(connection);

    if (statement == nullptr)
    {
        error = "Failed to initialise prepared statement.";
    }
}

Statement::~Statement()
{
    if (statement != nullptr)
    {
        mysql_stmt_close(statement);
    }
}

bool Statement::prepare(const std::string& query)
{
    error.clear();
    parameters.clear();

    if (statement == nullptr)
    {
        error = "Invalid prepared statement.";
        return false;
    }

    if (mysql_stmt_prepare(
        statement,
        query.c_str(),
                           static_cast<unsigned long>(query.length())
    ) != 0)
    {
        error = mysql_stmt_error(statement);
        return false;
    }

    unsigned long parameterCount = mysql_stmt_param_count(statement);

    parameters.resize(parameterCount);

    return true;
}

bool Statement::bindInt64(std::size_t index, std::int64_t value)
{
    error.clear();

    if (index == 0 || index > parameters.size())
    {
        error = "Invalid parameter index.";
        return false;
    }

    Parameter& parameter = parameters[index - 1];

    parameter.type = Parameter::Type::Integer;
    parameter.integerValue = value;
    parameter.bound = true;

    return true;
}

bool Statement::bindString(
    std::size_t index,
    const std::string& value
)
{
    error.clear();

    if (index == 0 || index > parameters.size())
    {
        error = "Invalid parameter index.";
        return false;
    }

    Parameter& parameter = parameters[index - 1];

    parameter.type = Parameter::Type::String;
    parameter.stringValue = value;
    parameter.bound = true;

    return true;
}

bool Statement::execute()
{
    error.clear();

    if (statement == nullptr)
    {
        error = "Invalid prepared statement.";
        return false;
    }

    std::vector<MYSQL_BIND> bindings(parameters.size());
    std::vector<unsigned long> lengths(parameters.size());

    for (std::size_t i = 0; i < parameters.size(); ++i)
    {
        const Parameter& parameter = parameters[i];

        if (!parameter.bound)
        {
            error = "Parameter " + std::to_string(i + 1)
            + " has not been bound.";
            return false;
        }

        bindings[i] = MYSQL_BIND{};

        if (parameter.type == Parameter::Type::Integer)
        {
            bindings[i].buffer_type = MYSQL_TYPE_LONGLONG;
            bindings[i].buffer = const_cast<std::int64_t*>(
                &parameter.integerValue
            );
            bindings[i].is_unsigned = 0;
        }
        else
        {
            lengths[i] = static_cast<unsigned long>(
                parameter.stringValue.size()
            );

            bindings[i].buffer_type = MYSQL_TYPE_STRING;
            bindings[i].buffer = const_cast<char*>(
                parameter.stringValue.data()
            );
            bindings[i].buffer_length = lengths[i];
            bindings[i].length = &lengths[i];
        }
    }

    if (!bindings.empty())
    {
        if (mysql_stmt_bind_param(statement, bindings.data()) != 0)
        {
            error = mysql_stmt_error(statement);
            return false;
        }
    }

    if (mysql_stmt_execute(statement) != 0)
    {
        error = mysql_stmt_error(statement);
        return false;
    }

    return true;
}

bool Statement::fetchRows(Rows& rows)
{
    error.clear();
    rows.clear();

    if (statement == nullptr)
    {
        error = "Invalid prepared statement.";
        return false;
    }

    MYSQL_RES* metadata = mysql_stmt_result_metadata(statement);

    if (metadata == nullptr)
    {
        if (mysql_stmt_field_count(statement) == 0)
        {
            error = "Statement does not produce result rows.";
        }
        else
        {
            error = mysql_stmt_error(statement);
        }

        return false;
    }

    unsigned int fieldCount = mysql_num_fields(metadata);
    mysql_free_result(metadata);

    if (mysql_stmt_store_result(statement) != 0)
    {
        error = mysql_stmt_error(statement);
        return false;
    }

    std::vector<MYSQL_BIND> bindings(fieldCount);
    std::vector<char> placeholders(fieldCount);
    std::vector<unsigned long> lengths(fieldCount);
    std::vector<my_bool> nullFlags(fieldCount);
    std::vector<my_bool> errorFlags(fieldCount);

    for (unsigned int i = 0; i < fieldCount; ++i)
    {
        bindings[i] = MYSQL_BIND{};

        bindings[i].buffer_type = MYSQL_TYPE_STRING;
        bindings[i].buffer = &placeholders[i];
        bindings[i].buffer_length = 1;
        bindings[i].length = &lengths[i];
        bindings[i].is_null = &nullFlags[i];
        bindings[i].error = &errorFlags[i];
    }

    if (mysql_stmt_bind_result(statement, bindings.data()) != 0)
    {
        error = mysql_stmt_error(statement);
        mysql_stmt_free_result(statement);
        return false;
    }

    while (true)
    {
        int status = mysql_stmt_fetch(statement);

        if (status == MYSQL_NO_DATA)
        {
            break;
        }

        if (status != 0 && status != MYSQL_DATA_TRUNCATED)
        {
            error = mysql_stmt_error(statement);
            rows.clear();
            mysql_stmt_free_result(statement);
            return false;
        }

        Row row;
        row.reserve(fieldCount);

        for (unsigned int i = 0; i < fieldCount; ++i)
        {
            if (nullFlags[i])
            {
                row.emplace_back(std::nullopt);
                continue;
            }

            std::vector<char> buffer(
                lengths[i] == 0 ? 1 : lengths[i]
            );

            unsigned long actualLength = 0;

            MYSQL_BIND column{};

            column.buffer_type = MYSQL_TYPE_STRING;
            column.buffer = buffer.data();
            column.buffer_length = lengths[i];
            column.length = &actualLength;

            if (mysql_stmt_fetch_column(
                statement,
                &column,
                i,
                0
            ) != 0)
            {
                error = mysql_stmt_error(statement);
                rows.clear();
                mysql_stmt_free_result(statement);
                return false;
            }

            row.emplace_back(
                std::string(buffer.data(), actualLength)
            );
        }

        rows.push_back(std::move(row));
    }

    mysql_stmt_free_result(statement);

    return true;
}

std::string Statement::getError() const
{
    return error;
}

std::uint64_t Statement::getInsertId() const
{
    if (statement == nullptr)
    {
        return 0;
    }

    return static_cast<std::uint64_t>(
        mysql_stmt_insert_id(statement)
    );
}

std::uint64_t Statement::getAffectedRows() const
{
    if (statement == nullptr)
    {
        return 0;
    }

    return static_cast<std::uint64_t>(
        mysql_stmt_affected_rows(statement)
    );
}

unsigned int Statement::getErrorCode() const
{
    if (statement == nullptr)
    {
        return 0;
    }

    return mysql_stmt_errno(statement);
}
