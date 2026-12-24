-- ============================================================
--  База данных PostgreSQL для менеджера паролей
--  Создание: CREATE DATABASE passwords_db;
--            \c passwords_db
--            выполнение этого скрипта
--  Примечание: сами пароли НЕ хранятся в открытом виде.
--  Поле password_enc содержит AES-256-CBC(base64) от пароля,
--  ключ шифрования выводится из мастер-пароля (PBKDF2).
-- ============================================================

CREATE TABLE IF NOT EXISTS app_settings (
    key   VARCHAR(64) PRIMARY KEY,   -- master_kdf_salt / master_ver_salt / master_verifier
    value TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS categories (
    id   SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS records (
    id           SERIAL PRIMARY KEY,
    service      VARCHAR(200) NOT NULL,           -- название сервиса
    login        VARCHAR(200) NOT NULL DEFAULT '',-- логин учётной записи
    password_enc TEXT NOT NULL,                   -- зашифрованный пароль (base64: IV || AES-256-CBC)
    category_id  INTEGER REFERENCES categories(id) ON DELETE SET NULL,
    created_at   TIMESTAMP NOT NULL DEFAULT NOW(),
    updated_at   TIMESTAMP NOT NULL DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_records_service ON records (service);
CREATE INDEX IF NOT EXISTS idx_records_category ON records (category_id);

-- Справочник категорий (демонстрационные данные)
INSERT INTO categories (name) VALUES
    ('Соцсети'), ('Почта'), ('Работа'), ('Финансы')
ON CONFLICT DO NOTHING;

COMMENT ON TABLE records IS 'Хранилище записей менеджера паролей; password_enc шифруется AES-256-CBC ключом из мастер-пароля';
