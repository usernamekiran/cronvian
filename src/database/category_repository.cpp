
#include "category_repository.h"
#include "statement.h"

CategoryRepository::CategoryRepository(Database& database)
    : database(database)
{
}

bool CategoryRepository::getAllActive(
    std::vector<Category>& categories
)
{
    error.clear();
    categories.clear();

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "SELECT id, name, colour, is_default, is_active "
        "FROM categories "
        "WHERE is_active = TRUE "
        "ORDER BY name"
    ))
    {
        error = statement.getError();
        return false;
    }

    Statement::Rows rows;

    if (!statement.execute() || !statement.fetchRows(rows))
    {
        error = statement.getError();
        return false;
    }

    for (const auto& row : rows)
    {
        if (row.size() != 5 ||
            !row[0] || !row[1] || !row[2] ||
            !row[3] || !row[4])
        {
            error = "Invalid category data returned by database.";
            categories.clear();
            return false;
        }

        Category category;

        category.id = std::stoull(*row[0]);
        category.name = *row[1];
        category.colour = *row[2];
        category.isDefault = (*row[3] == "1");
        category.isActive = (*row[4] == "1");

        categories.push_back(std::move(category));
    }

    return true;
}

bool CategoryRepository::getById(
    std::uint64_t id,
    Category& category
)
{
    error.clear();

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "SELECT id, name, colour, is_default, is_active "
        "FROM categories "
        "WHERE id = ?"
    ))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.bindInt64(1, static_cast<std::int64_t>(id)))
    {
        error = statement.getError();
        return false;
    }

    Statement::Rows rows;

    if (!statement.execute() || !statement.fetchRows(rows))
    {
        error = statement.getError();
        return false;
    }

    if (rows.empty())
    {
        error = "Category not found.";
        return false;
    }

    const auto& row = rows.front();

    if (row.size() != 5 ||
        !row[0] || !row[1] || !row[2] ||
        !row[3] || !row[4])
    {
        error = "Invalid category data returned by database.";
        return false;
    }

    category.id = std::stoull(*row[0]);
    category.name = *row[1];
    category.colour = *row[2];
    category.isDefault = (*row[3] == "1");
    category.isActive = (*row[4] == "1");

    return true;
}

bool CategoryRepository::create(
    const std::string& name,
    const std::string& colour,
    std::uint64_t& newId
)
{
    error.clear();
    newId = 0;

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "INSERT INTO categories (name, colour) "
        "VALUES (?, ?)"
    ))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.bindString(1, name) ||
        !statement.bindString(2, colour))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statement.getError();
        return false;
    }

    newId = statement.getInsertId();
    return true;
}

bool CategoryRepository::rename(
    std::uint64_t id,
    const std::string& name
)
{
    error.clear();

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "UPDATE categories SET name = ? WHERE id = ?"
    ))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.bindString(1, name) ||
        !statement.bindInt64(2, static_cast<std::int64_t>(id)))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statement.getError();
        return false;
    }

    if (statement.getAffectedRows() == 0)
    {
        Category existing;

        if (!getById(id, existing))
        {
            error = "Category not found.";
            return false;
        }
    }

    return true;
}

bool CategoryRepository::updateColour(
    std::uint64_t id,
    const std::string& colour
)
{
    error.clear();

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "UPDATE categories SET colour = ? WHERE id = ?"
    ))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.bindString(1, colour) ||
        !statement.bindInt64(2, static_cast<std::int64_t>(id)))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statement.getError();
        return false;
    }

    if (statement.getAffectedRows() == 0)
    {
        Category existing;

        if (!getById(id, existing))
        {
            error = "Category not found.";
            return false;
        }
    }

    return true;
}

bool CategoryRepository::setActive(
    std::uint64_t id,
    bool active
)
{
    error.clear();

    if (!database.isConnected())
    {
        error = "Database is not connected.";
        return false;
    }

    Statement statement(database.getConnection());

    if (!statement.prepare(
        "UPDATE categories SET is_active = ? WHERE id = ?"
    ))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.bindInt64(1, active ? 1 : 0) ||
        !statement.bindInt64(2, static_cast<std::int64_t>(id)))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statement.getError();
        return false;
    }

    if (statement.getAffectedRows() == 0)
    {
        Category existing;

        if (!getById(id, existing))
        {
            error = "Category not found.";
            return false;
        }
    }

    return true;
}

std::string CategoryRepository::getError() const
{
    return error;
}
