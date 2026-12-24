#include "loginwindow.h"
#include "crypto.h"
#include "passwordgenerator.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>

LoginWindow::LoginWindow(Database* db, QWidget* parent)
    : QDialog(parent), m_db(db) {
    setWindowTitle("Пароли — вход");
    setFixedSize(420, 460);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 32, 36, 32);
    layout->setSpacing(14);

    auto* icon = new QLabel("🔑");
    icon->setAlignment(Qt::AlignCenter);
    icon->setStyleSheet("font-size: 44px;");

    m_title = new QLabel("Пароли");
    m_title->setAlignment(Qt::AlignCenter);
    m_title->setStyleSheet("font-size: 30px; font-weight: 700;");

    m_hint = new QLabel;
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setWordWrap(true);
    m_hint->setStyleSheet("color: #8e8e93; font-size: 13px;");

    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText("Мастер-пароль");

    m_confirm = new QLineEdit;
    m_confirm->setEchoMode(QLineEdit::Password);
    m_confirm->setPlaceholderText("Повторите мастер-пароль");

    auto* btn = new QPushButton("Войти");
    connect(btn, &QPushButton::clicked, this, &LoginWindow::onSubmit);

    layout->addWidget(icon);
    layout->addWidget(m_title);
    layout->addWidget(m_hint);
    layout->addSpacing(6);
    layout->addWidget(m_password);
    layout->addWidget(m_confirm);
    layout->addSpacing(6);
    layout->addWidget(btn);
    layout->addStretch();

    bool exists = false;
    QString err;
    if (m_db->masterExists(exists, err)) {
        m_firstRun = !exists;
    } else {
        QMessageBox::critical(this, "Ошибка", err);
        m_firstRun = true;
    }

    if (m_firstRun) {
        m_title->setText("Создайте мастер-пароль");
        m_hint->setText("Мастер-пароль защищает все ваши записи.\n"
                        "Минимум 8 символов. Восстановить его невозможно — "
                        "запишите и храните в надёжном месте.");
        btn->setText("Создать");
        m_confirm->show();
    } else {
        m_hint->setText("Введите мастер-пароль,\nчтобы получить доступ к хранилищу.");
        m_confirm->hide();
        QByteArray kdfSalt, verSalt, verifier;
        if (m_db->loadMasterParams(kdfSalt, verSalt, verifier, err)) {
            m_kdfSalt = kdfSalt;
            m_verSalt = verSalt;
            m_verifier = verifier;
        }
    }
    connect(m_password, &QLineEdit::returnPressed, this, &LoginWindow::onSubmit);
}

void LoginWindow::onSubmit() {
    QString pass = m_password->text();
    if (m_firstRun) {
        if (pass.size() < 8) {
            QMessageBox::warning(this, "Пароли", "Мастер-пароль должен содержать минимум 8 символов.");
            return;
        }
        if (pass != m_confirm->text()) {
            QMessageBox::warning(this, "Пароли", "Пароли не совпадают.");
            return;
        }
        m_kdfSalt = Crypto::randomBytes(16);
        m_verSalt = Crypto::randomBytes(16);
        m_verifier = Crypto::pbkdf2Sha256(pass.toUtf8(), m_verSalt,
                                          Crypto::PBKDF2_ITERATIONS, 32);
        m_key = Crypto::deriveKey(pass, m_kdfSalt);
        QString err;
        if (!m_db->saveMaster(m_kdfSalt, m_verSalt, m_verifier, err)) {
            QMessageBox::critical(this, "Ошибка", err);
            return;
        }
        
        struct Demo { const char* service; const char* login; const char* pass; int cat; };
        const Demo demos[] = {
            { "VK",               "ivan.petrov",           "K9#mQx2$vL",     1 },
            { "Telegram",         "+7 900 123-45-67",      "Tg!secure88",    1 },
            { "Gmail",            "ivan.petrov@gmail.com", "Gm4il#Pass2024", 2 },
            { "Яндекс.Почта",     "vanya@yandex.ru",       "Yd#77xkQ",       2 },
            { "GitHub",           "ivanov-dev",            "Gh&wC0de99x",    3 },
            { "GitLab",           "ivanov-dev",            "Gl$Pass1x",      3 },
            { "СберБанк Онлайн",  "+7 900 123-45-67",      "Sb#N1ce!42",     4 },
            { "Steam",            "vanya",                 "St3am!Pow3r",   -1 }
        };
        bool empty = true;
        if (m_db->recordsEmpty(empty, err) && empty) {
            for (const Demo& d : demos)
                m_db->insertRecord(d.service, d.login,
                                   Crypto::encryptToBase64(m_key, d.pass), d.cat, err);
        }
        accept();
        return;
    }

    if (m_verifier.isEmpty()) {
        QMessageBox::critical(this, "Ошибка", "Не удалось загрузить параметры мастер-пароля.");
        return;
    }
    QByteArray candidate = Crypto::pbkdf2Sha256(pass.toUtf8(), m_verSalt,
                                                Crypto::PBKDF2_ITERATIONS, 32);
    if (!Crypto::constantTimeEquals(candidate, m_verifier)) {
        QMessageBox::warning(this, "Пароли", "Неверный мастер-пароль.");
        return;
    }
    m_key = Crypto::deriveKey(pass, m_kdfSalt);
    accept();
}
