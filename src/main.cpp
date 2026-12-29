#include <iostream>

#include "database/database.h"
#include "database/statement.h"

int main()
{
    Database db;

    if (!db.connect(
        "/home/usernamekiran/.config/daybook/database.cnf"
    ))
    // Test transaction state.
    if (db.isTransactionActive())
    {
        std::cerr << "Unexpected active transaction.\n";
        return 1;
    }

    // Test commit without an active transaction.
    if (db.commit())
    {
        std::cerr << "Commit unexpectedly succeeded.\n";
        return 1;
    }

    std::cout << "Commit without transaction correctly rejected.\n";

    // Begin transaction.
    if (!db.beginTransaction())
    {
        std::cerr << db.getError() << '\n';
        return 1;
    }

    if (!db.isTransactionActive())
    {
        std::cerr << "Transaction state was not updated.\n";
        return 1;
    }

    // Test nested transaction.
    if (db.beginTransaction())
    {
        std::cerr << "Nested transaction unexpectedly succeeded.\n";
        return 1;
    }

    std::cout << "Nested transaction correctly rejected.\n";

    // Roll back.
    if (!db.rollback())
    {
        std::cerr << db.getError() << '\n';
        return 1;
    }

    if (db.isTransactionActive())
    {
        std::cerr << "Transaction state was not reset.\n";
        return 1;
    }

        std::cout << "Transaction state tests passed.\n";
    {
        std::cerr << db.getError() << '\n';
        return 1;
    }

    if (!db.beginTransaction())
    {
        std::cerr << db.getError() << '\n';
        return 1;
    }

    Statement insert(db.getConnection());

    if (!insert.prepare(
        "INSERT INTO categories (name, colour) "
        "VALUES (?, ?)"
    ))
    {
        std::cerr << insert.getError() << '\n';
        db.rollback();
        return 1;
    }

    if (!insert.bindString(1, "Transaction Test") ||
        !insert.bindString(2, "#123456"))
    {
        std::cerr << insert.getError() << '\n';
        db.rollback();
        return 1;
    }

    if (!insert.execute())
    {
        std::cerr << insert.getError() << '\n';
        db.rollback();
        return 1;
    }

    if (!db.commit())
    {
        std::cerr << db.getError() << '\n';
        return 1;
    }

    std::cout << "Transaction committed successfully.\n";

    return 0;
}
