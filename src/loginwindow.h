#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QDialog>
#include "database.h"

class QLineEdit;
class QLabel;

class LoginWindow : public QDialog {
    Q_OBJECT
public:
    explicit LoginWindow(Database* db, QWidget* parent = nullptr);

    QByteArray key() const { return m_key; }
    Database* database() const { return m_db; }

private slots:
    void onSubmit();

private:
    Database* m_db;
    bool m_firstRun = false;
    QByteArray m_kdfSalt;
    QByteArray m_verSalt;
    QByteArray m_verifier;
    QByteArray m_key;
    QLineEdit* m_password = nullptr;
    QLineEdit* m_confirm = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_hint = nullptr;
};
#endif 
