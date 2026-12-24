#ifndef DATABASE_H
#define DATABASE_H

#include <QString>
#include <QVector>
#include <QPair>
#include <QSqlDatabase>

struct PasswordRecord {
    int id = 0;
    QString service;
    QString login;
    QString passwordEnc;   
    int categoryId = -1;   
    QString category;      
    QString updatedAt;
};

class Database {
public:
    bool connect(QString& error);
    void disconnect();
    bool connected() const { return m_db.isOpen(); }
    const QString& lastError() const { return m_error; }

    bool ensureSchema(QString& error);

    bool masterExists(bool& exists, QString& error);
    bool loadMasterParams(QByteArray& kdfSalt, QByteArray& verSalt,
                          QByteArray& verifier, QString& error);
    bool saveMaster(const QByteArray& kdfSalt, const QByteArray& verSalt,
                    const QByteArray& verifier, QString& error);

    bool loadCategories(QVector<QPair<int, QString>>& out, QString& error);
    bool addCategory(const QString& name, int& newId, QString& error);

    bool recordsEmpty(bool& empty, QString& error);
    bool insertRecord(const QString& service, const QString& login,
                      const QString& passwordEnc, int categoryId, QString& error);
    bool updateRecord(int id, const QString& service, const QString& login,
                      const QString& passwordEnc, int categoryId, QString& error);
    bool deleteRecord(int id, QString& error);
    bool loadRecords(QVector<PasswordRecord>& out, QString& error);

private:
    QSqlDatabase m_db;
    QString m_error;
};

#endif 
