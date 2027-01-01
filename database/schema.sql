-- ============================================================
-- cronvian
-- database schema
-- mariaDB 11.8+
-- schema version: 1
-- ============================================================

-- ============================================================
-- 1. currencies
-- ============================================================

CREATE TABLE IF NOT EXISTS currencies (
    code CHAR(3)
        CHARACTER SET ascii
        COLLATE ascii_bin
        NOT NULL,

    name VARCHAR(100) NOT NULL,

    minor_unit TINYINT UNSIGNED NOT NULL DEFAULT 2,

    PRIMARY KEY (code),

    CONSTRAINT chk_currency_minor_unit
        CHECK (minor_unit <= 4)

) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_unicode_ci;


-- ============================================================
-- 2. application settings
-- ============================================================

CREATE TABLE IF NOT EXISTS app_settings (
    setting_key VARCHAR(100) NOT NULL,

    setting_value VARCHAR(255) NOT NULL,

    PRIMARY KEY (setting_key)

) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_unicode_ci;


-- ============================================================
-- 3. categories
-- ============================================================

CREATE TABLE IF NOT EXISTS categories (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,

    name VARCHAR(100) NOT NULL,

    colour CHAR(7) NOT NULL,

    is_default BOOLEAN NOT NULL DEFAULT FALSE,

    is_active BOOLEAN NOT NULL DEFAULT TRUE,

    -- nnly active categories need unique names
    -- inactive categories produce NULL and can share names

    active_name VARCHAR(100)
        GENERATED ALWAYS AS (
            CASE
                WHEN is_active = TRUE THEN LOWER(name)
                ELSE NULL
            END
        ) VIRTUAL,

    created_at DATETIME(6) NOT NULL
        DEFAULT CURRENT_TIMESTAMP(6),

    updated_at DATETIME(6) NOT NULL
        DEFAULT CURRENT_TIMESTAMP(6)
        ON UPDATE CURRENT_TIMESTAMP(6),

    PRIMARY KEY (id),

    UNIQUE KEY uq_categories_active_name (active_name),

    CONSTRAINT chk_category_colour
        CHECK (colour REGEXP '^#[0-9A-Fa-f]{6}$')

) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_unicode_ci;


-- ============================================================
-- 4. transactions
-- ============================================================

CREATE TABLE IF NOT EXISTS transactions (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3)
        CHARACTER SET ascii
        COLLATE ascii_bin
        NOT NULL,

    category_id BIGINT UNSIGNED NOT NULL,

    transaction_date DATE NOT NULL,

    notes TEXT NULL,

    -- soft deletion allows recovery of accidentally deleted transactions

    deleted_at DATETIME(6) NULL,

    created_at DATETIME(6) NOT NULL
        DEFAULT CURRENT_TIMESTAMP(6),

    updated_at DATETIME(6) NOT NULL
        DEFAULT CURRENT_TIMESTAMP(6)
        ON UPDATE CURRENT_TIMESTAMP(6),

    PRIMARY KEY (id),

    CONSTRAINT chk_transaction_amount
        CHECK (amount > 0),

    CONSTRAINT fk_transaction_currency
        FOREIGN KEY (currency_code)
        REFERENCES currencies (code)
        ON UPDATE RESTRICT
        ON DELETE RESTRICT,

    CONSTRAINT fk_transaction_category
        FOREIGN KEY (category_id)
        REFERENCES categories (id)
        ON UPDATE RESTRICT
        ON DELETE RESTRICT,

    INDEX idx_transactions_date (transaction_date),

    INDEX idx_transactions_category_date
        (category_id, transaction_date),

    INDEX idx_transactions_currency (currency_code),

    INDEX idx_transactions_deleted_at (deleted_at)

) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_unicode_ci;


-- ============================================================
-- 5. initial data
-- ============================================================

-- default currency

INSERT IGNORE INTO currencies
    (code, name, minor_unit)
VALUES
    ('INR', 'Indian Rupee', 2);


-- default application settings

INSERT IGNORE INTO app_settings
    (setting_key, setting_value)
VALUES
    ('default_currency', 'INR');


-- default expense categories

INSERT IGNORE INTO categories
    (name, colour, is_default)
VALUES
    ('Food',          '#E6A23C', TRUE),
    ('Groceries',     '#4AAB88', TRUE),
    ('Vehicles',      '#3988C9', TRUE),
    ('Transport',     '#43A6A6', TRUE),
    ('Shopping',      '#A16BC1', TRUE),
    ('Bills',         '#D36B6B', TRUE),
    ('Health',        '#D28BBA', TRUE),
    ('Entertainment', '#B36B91', TRUE),
    ('Education',     '#6685C5', TRUE),
    ('Travel',        '#43A6C6', TRUE),
    ('Farms',         '#788C3D', TRUE),
    ('Other',         '#929292', TRUE);


-- ============================================================
-- 6. schema version
-- ============================================================

INSERT INTO app_settings
    (setting_key, setting_value)
VALUES
    ('schema_version', '1')
ON DUPLICATE KEY UPDATE
    setting_value = VALUES(setting_value);

-- ============================================================
-- END OF SCHEMA
-- ============================================================
