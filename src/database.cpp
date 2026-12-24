#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QSettings>
#include <QCoreApplication>
#include <QDateTime>
#include <QVariant>

bool Database::connect(QString& error) {
    
    QSettings cfg(QCoreApplication::applicationDirPath() + "/db.ini", QSettings::IniFormat);
    QString host = cfg.value("db/host", "localhost").toString();
    int port     = cfg.value("db/port", 5432).toInt();
    QString name = cfg.value("db/name", "passwords_db").toString();
    QString user = cfg.value("db/user", "postgres").toString();
    QString pass = cfg.value("db/password", "postgres").toString();

    m_db = QSqlDatabase::addDatabase("QPSQL");
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(name);
    m_db.setUserName(user);
    m_db.setPassword(pass);

    if (!m_db.open()) {
        m_error = m_db.lastError().text();
        error = m_error;
        return false;
    }
    return true;
}

void Database::disconnect() {
    if (m_db.isOpen()) m_db.close();
}

bool Database::ensureSchema(QString& error) {
    const QStringList stmts = {
        "CREATE TABLE IF NOT EXISTS app_settings ("
        "  key   VARCHAR(64) PRIMARY KEY,"
        "  value TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS categories ("
        "  id   SERIAL PRIMARY KEY,"
        "  name VARCHAR(100) NOT NULL UNIQUE)",

        "CREATE TABLE IF NOT EXISTS records ("
        "  id           SERIAL PRIMARY KEY,"
        "  service      VARCHAR(200) NOT NULL,"
        "  login        VARCHAR(200) NOT NULL DEFAULT '',"
        "  password_enc TEXT NOT NULL,"
        "  category_id  INTEGER REFERENCES categories(id) ON DELETE SET NULL,"
        "  created_at   TIMESTAMP NOT NULL DEFAULT NOW(),"
        "  updated_at   TIMESTAMP NOT NULL DEFAULT NOW())",

        "INSERT INTO categories (name) VALUES ('Соцсети'), ('Почта'),"
        " ('Работа'), ('Финансы') ON CONFLICT DO NOTHING"
    };
    for (const QString& s : stmts) {
        QSqlQuery q(m_db);
        if (!q.exec(s)) {
            m_error = q.lastError().text();
            error = m_error;
            return false;
        }
    }
    return true;
}

bool Database::masterExists(bool& exists, QString& error) {
    QSqlQuery q(m_db);
    q.prepare("SELECT COUNT(*) FROM app_settings WHERE key = 'master_verifier'");
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    exists = false;
    if (q.next()) exists = q.value(0).toInt() > 0;
    return true;
}

bool Database::loadMasterParams(QByteArray& kdfSalt, QByteArray& verSalt,
                                QByteArray& verifier, QString& error) {
    QSqlQuery q(m_db);
    q.prepare("SELECT key, value FROM app_settings "
              "WHERE key IN ('master_kdf_salt', 'master_ver_salt', 'master_verifier')");
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    while (q.next()) {
        QString k = q.value(0).toString();
        QString v = q.value(1).toString();
        if (k == "master_kdf_salt") kdfSalt = QByteArray::fromHex(v.toLatin1());
        else if (k == "master_ver_salt") verSalt = QByteArray::fromHex(v.toLatin1());
        else if (k == "master_verifier") verifier = QByteArray::fromHex(v.toLatin1());
    }
    return true;
}

bool Database::saveMaster(const QByteArray& kdfSalt, const QByteArray& verSalt,
                          const QByteArray& verifier, QString& error) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO app_settings (key, value) VALUES (:k, :v) "
              "ON CONFLICT (key) DO UPDATE SET value = EXCLUDED.value");
    struct { const char* key; QByteArray val; } items[3] = {
        { "master_kdf_salt", kdfSalt.toHex() },
        { "master_ver_salt", verSalt.toHex() },
        { "master_verifier", verifier.toHex() }
    };
    for (const auto& it : items) {
        q.bindValue(":k", it.key);
        q.bindValue(":v", QString::fromLatin1(it.val));
        if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    }
    return true;
}

bool Database::loadCategories(QVector<QPair<int, QString>>& out, QString& error) {
    out.clear();
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, name FROM categories ORDER BY id")) {
        m_error = q.lastError().text(); error = m_error; return false;
    }
    while (q.next())
        out.append(qMakePair(q.value(0).toInt(), q.value(1).toString()));
    return true;
}

bool Database::addCategory(const QString& name, int& newId, QString& error) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO categories (name) VALUES (:name) ON CONFLICT (name) DO NOTHING");
    q.bindValue(":name", name);
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    QSqlQuery q2(m_db);
    q2.prepare("SELECT id FROM categories WHERE name = :name");
    q2.bindValue(":name", name);
    if (!q2.exec() || !q2.next()) { m_error = q2.lastError().text(); error = m_error; return false; }
    newId = q2.value(0).toInt();
    return true;
}

bool Database::recordsEmpty(bool& empty, QString& error) {
    QSqlQuery q(m_db);
    if (!q.exec("SELECT COUNT(*) FROM records")) {
        m_error = q.lastError().text(); error = m_error; return false;
    }
    empty = true;
    if (q.next()) empty = q.value(0).toInt() == 0;
    return true;
}

bool Database::insertRecord(const QString& service, const QString& login,
                            const QString& passwordEnc, int categoryId, QString& error) {
    QSqlQuery q(m_db);
    if (categoryId > 0) {
        q.prepare("INSERT INTO records (service, login, password_enc, category_id, updated_at) "
                  "VALUES (:s, :l, :p, :c, NOW())");
        q.bindValue(":c", categoryId);
    } else {
        q.prepare("INSERT INTO records (service, login, password_enc, updated_at) "
                  "VALUES (:s, :l, :p, NOW())");
    }
    q.bindValue(":s", service);
    q.bindValue(":l", login);
    q.bindValue(":p", passwordEnc);
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    return true;
}

bool Database::updateRecord(int id, const QString& service, const QString& login,
                            const QString& passwordEnc, int categoryId, QString& error) {
    QSqlQuery q(m_db);
    if (categoryId > 0) {
        q.prepare("UPDATE records SET service = :s, login = :l, password_enc = :p, "
                  "category_id = :c, updated_at = NOW() WHERE id = :id");
        q.bindValue(":c", categoryId);
    } else {
        q.prepare("UPDATE records SET service = :s, login = :l, password_enc = :p, "
                  "category_id = NULL, updated_at = NOW() WHERE id = :id");
    }
    q.bindValue(":s", service);
    q.bindValue(":l", login);
    q.bindValue(":p", passwordEnc);
    q.bindValue(":id", id);
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    return true;
}

bool Database::deleteRecord(int id, QString& error) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM records WHERE id = :id");
    q.bindValue(":id", id);
    if (!q.exec()) { m_error = q.lastError().text(); error = m_error; return false; }
    return true;
}

bool Database::loadRecords(QVector<PasswordRecord>& out, QString& error) {
    out.clear();
    QSqlQuery q(m_db);
    if (!q.exec("SELECT r.id, r.service, r.login, r.password_enc, r.category_id, "
                "r.updated_at, c.name "
                "FROM records r LEFT JOIN categories c ON c.id = r.category_id "
                "ORDER BY r.service")) {
        m_error = q.lastError().text(); error = m_error; return false;
    }
    while (q.next()) {
        PasswordRecord r;
        r.id = q.value(0).toInt();
        r.service = q.value(1).toString();
        r.login = q.value(2).toString();
        r.passwordEnc = q.value(3).toString();
        r.categoryId = q.value(4).isNull() ? -1 : q.value(4).toInt();
        r.updatedAt = q.value(5).toDateTime().toString("dd.MM.yyyy hh:mm");
        r.category = q.value(6).toString();
        out.append(r);
    }
    return true;
}
