
#include "category_repository.h"
#include "statement.h"

#include <cctype>
#include <cstdint>
#include <limits>
#include <utility>

namespace
{

    bool normaliseName(
        const std::string& input,
        std::string& output
    )
    {
        std::size_t first = 0;
        std::size_t last = input.size();

        while (first < last &&
            std::isspace(static_cast<unsigned char>(input[first])))
        {
            ++first;
        }

        while (last > first &&
            std::isspace(static_cast<unsigned char>(input[last - 1])))
        {
            --last;
        }

        output = input.substr(first, last - first);

        if (output.empty())
        {
            return false;
        }

        // Validate UTF-8 and count Unicode characters.
        std::size_t characters = 0;

        for (std::size_t i = 0; i < output.size();)
        {
            unsigned char c =
            static_cast<unsigned char>(output[i]);

            std::size_t length = 0;
            std::uint32_t codepoint = 0;

            if (c <= 0x7F)
            {
                length = 1;
                codepoint = c;
            }
            else if (c >= 0xC2 && c <= 0xDF)
            {
                length = 2;
                codepoint = c & 0x1F;
            }
            else if (c >= 0xE0 && c <= 0xEF)
            {
                length = 3;
                codepoint = c & 0x0F;
            }
            else if (c >= 0xF0 && c <= 0xF4)
            {
                length = 4;
                codepoint = c & 0x07;
            }
            else
            {
                return false;
            }

            if (i + length > output.size())
            {
                return false;
            }

            for (std::size_t j = 1; j < length; ++j)
            {
                unsigned char continuation =
                static_cast<unsigned char>(output[i + j]);

                if ((continuation & 0xC0) != 0x80)
                {
                    return false;
                }

                codepoint =
                (codepoint << 6) | (continuation & 0x3F);
            }

            // Reject overlong encodings, surrogate codepoints,
            // and values outside the Unicode range.
            if ((length == 2 && codepoint < 0x80) ||
                (length == 3 && codepoint < 0x800) ||
                (length == 4 && codepoint < 0x10000) ||
                (codepoint >= 0xD800 && codepoint <= 0xDFFF) ||
                codepoint > 0x10FFFF)
            {
                return false;
            }

            ++characters;
            i += length;
        }

        return characters <= 100;
    }

    bool isValidColour(const std::string& colour)
    {
        if (colour.size() != 7 || colour[0] != '#')
        {
            return false;
        }

        for (std::size_t i = 1; i < colour.size(); ++i)
        {
            if (!std::isxdigit(
                static_cast<unsigned char>(colour[i])
            ))
            {
                return false;
            }
        }

        return true;
    }

    bool isValidId(std::uint64_t id)
    {
        return id > 0 &&
        id <= static_cast<std::uint64_t>(
            std::numeric_limits<std::int64_t>::max()
        );
    }

    std::string statementError(const Statement& statement)
    {
        if (statement.getErrorCode() == 1062)
        {
            return "An active category with this name already exists.";
        }

        return statement.getError();
    }

} // namespace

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

    if (!isValidId(id))
    {
        error = "Invalid category ID.";
        return false;
    }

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

    std::string normalisedName;

    if (!normaliseName(name, normalisedName))
    {
        error = "Category name must contain 1–100 valid UTF-8 characters.";
        return false;
    }

    if (!isValidColour(colour))
    {
        error = "Invalid colour. Expected format: #RRGGBB.";
        return false;
    }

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

    if (!statement.bindString(1, normalisedName) ||
        !statement.bindString(2, colour))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statementError(statement);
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

    if (!isValidId(id))
    {
        error = "Invalid category ID.";
        return false;
    }

    std::string normalisedName;

    if (!normaliseName(name, normalisedName))
    {
        error = "Category name must contain 1–100 valid UTF-8 characters.";
        return false;
    }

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

    if (!statement.bindString(1, normalisedName) ||
        !statement.bindInt64(2, static_cast<std::int64_t>(id)))
    {
        error = statement.getError();
        return false;
    }

    if (!statement.execute())
    {
        error = statementError(statement);
        return false;
    }

    if (statement.getAffectedRows() == 0)
    {
        Category existing;

        if (!getById(id, existing))
        {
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

    if (!isValidId(id))
    {
        error = "Invalid category ID.";
        return false;
    }

    if (!isValidColour(colour))
    {
        error = "Invalid colour. Expected format: #RRGGBB.";
        return false;
    }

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

    if (!isValidId(id))
    {
        error = "Invalid category ID.";
        return false;
    }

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
        error = statementError(statement);
        return false;
    }

    if (statement.getAffectedRows() == 0)
    {
        Category existing;

        if (!getById(id, existing))
        {
            return false;
        }
    }

    return true;
}

std::string CategoryRepository::getError() const
{
    return error;
}
