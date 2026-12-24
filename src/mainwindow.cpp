#include "mainwindow.h"
#include "crypto.h"
#include "passwordgenerator.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDialog>
#include <QCheckBox>
#include <QSpinBox>
#include <QJsonDocument>
#include <QGuiApplication>
#include <QClipboard>
#include <QJsonObject>
#include <QJsonArray>


class GeneratorDialog : public QDialog {
public:
    explicit GeneratorDialog(QWidget* parent) : QDialog(parent) {
        setWindowTitle("Генератор паролей");
        setFixedSize(420, 430);
        auto* layout = new QGridLayout(this);
        layout->setContentsMargins(28, 24, 28, 24);
        layout->setVerticalSpacing(12);

        auto* title = new QLabel("Генератор паролей");
        title->setStyleSheet("font-size: 22px; font-weight: 700;");
        layout->addWidget(title, 0, 0, 1, 2);

        m_out = new QLineEdit;
        m_out->setReadOnly(true);
        m_out->setPlaceholderText("Нажмите «Сгенерировать»");
        m_out->setStyleSheet("font-size: 16px;");
        layout->addWidget(m_out, 1, 0, 1, 2);

        auto* lenLabel = new QLabel("Длина пароля");
        m_length = new QSpinBox;
        m_length->setRange(8, 64);
        m_length->setValue(16);
        layout->addWidget(lenLabel, 2, 0);
        layout->addWidget(m_length, 2, 1);

        m_lower = new QCheckBox("Строчные буквы (a–z)");
        m_upper = new QCheckBox("Прописные буквы (A–Z)");
        m_digits = new QCheckBox("Цифры (0–9)");
        m_special = new QCheckBox("Специальные символы");
        m_noSimilar = new QCheckBox("Исключить похожие символы (l, I, 1, O, 0, o)");
        m_lower->setChecked(true);
        m_upper->setChecked(true);
        m_digits->setChecked(true);
        m_special->setChecked(true);
        layout->addWidget(m_lower, 3, 0, 1, 2);
        layout->addWidget(m_upper, 4, 0, 1, 2);
        layout->addWidget(m_digits, 5, 0, 1, 2);
        layout->addWidget(m_special, 6, 0, 1, 2);
        layout->addWidget(m_noSimilar, 7, 0, 1, 2);

        auto* gen = new QPushButton("Сгенерировать");
        auto* copy = new QPushButton("Копировать");
        copy->setProperty("class", "ghost");
        layout->addWidget(gen, 8, 0);
        layout->addWidget(copy, 8, 1);

        connect(gen, &QPushButton::clicked, this, [this] {
            PasswordGenerator::Options o;
            o.length = m_length->value();
            o.lower = m_lower->isChecked();
            o.upper = m_upper->isChecked();
            o.digits = m_digits->isChecked();
            o.special = m_special->isChecked();
            o.excludeSimilar = m_noSimilar->isChecked();
            QString p = PasswordGenerator::generate(o);
            if (p.isEmpty()) {
                QMessageBox::warning(this, "Генератор", "Выберите хотя бы одну группу символов.");
                return;
            }
            m_out->setText(p);
        });
        connect(copy, &QPushButton::clicked, this, [this] {
            if (!m_out->text().isEmpty()) {
                QGuiApplication::clipboard()->setText(m_out->text());
                QMessageBox::information(this, "Генератор", "Пароль скопирован в буфер обмена.");
            }
        });
    }
    QString result() const { return m_out->text(); }
private:
    QSpinBox* m_length = nullptr;
    QCheckBox* m_lower = nullptr;
    QCheckBox* m_upper = nullptr;
    QCheckBox* m_digits = nullptr;
    QCheckBox* m_special = nullptr;
    QCheckBox* m_noSimilar = nullptr;
    QLineEdit* m_out = nullptr;
};

class RecordDialog : public QDialog {
public:
    RecordDialog(const QByteArray& key, const QVector<QPair<int, QString>>& categories,
                 QWidget* parent, const PasswordRecord* existing = nullptr)
        : QDialog(parent), m_key(key) {
        setWindowTitle(existing ? "Редактировать запись" : "Новая запись");
        setFixedSize(460, 460);
        auto* layout = new QGridLayout(this);
        layout->setContentsMargins(28, 24, 28, 24);
        layout->setVerticalSpacing(12);

        auto* title = new QLabel(existing ? "Редактировать запись" : "Новая запись");
        title->setStyleSheet("font-size: 22px; font-weight: 700;");
        layout->addWidget(title, 0, 0, 1, 2);

        layout->addWidget(new QLabel("Сервис"), 1, 0);
        m_service = new QLineEdit;
        layout->addWidget(m_service, 1, 1);

        layout->addWidget(new QLabel("Логин"), 2, 0);
        m_login = new QLineEdit;
        layout->addWidget(m_login, 2, 1);

        layout->addWidget(new QLabel("Пароль"), 3, 0);
        m_password = new QLineEdit;
        m_password->setEchoMode(QLineEdit::Password);
        auto* pwRow = new QHBoxLayout;
        pwRow->addWidget(m_password);
        auto* show = new QCheckBox("Показать");
        pwRow->addWidget(show);
        layout->addLayout(pwRow, 3, 1);
        connect(show, &QCheckBox::toggled, this, [this](bool on) {
            m_password->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
        });

        auto* gen = new QPushButton("Сгенерировать пароль");
        gen->setProperty("class", "ghost");
        layout->addWidget(gen, 4, 1);
        connect(gen, &QPushButton::clicked, this, [this] {
            GeneratorDialog dlg(this);
            if (dlg.exec() == QDialog::Accepted && !dlg.result().isEmpty())
                m_password->setText(dlg.result());
        });

        layout->addWidget(new QLabel("Категория"), 5, 0);
        m_category = new QComboBox;
        m_category->addItem("Без категории", -1);
        for (const auto& c : categories)
            m_category->addItem(c.second, c.first);
        layout->addWidget(m_category, 5, 1);

        auto* buttons = new QHBoxLayout;
        auto* cancel = new QPushButton("Отмена");
        cancel->setProperty("class", "ghost");
        auto* ok = new QPushButton("Сохранить");
        buttons->addWidget(cancel);
        buttons->addWidget(ok);
        layout->addLayout(buttons, 6, 0, 1, 2);

        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(ok, &QPushButton::clicked, this, [this] {
            if (m_service->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, "Пароли", "Укажите название сервиса.");
                return;
            }
            accept();
        });

        if (existing) {
            m_service->setText(existing->service);
            m_login->setText(existing->login);
            QString pw;
            Crypto::decryptFromBase64(m_key, existing->passwordEnc, pw);
            m_password->setText(pw);
            m_category->setCurrentIndex(m_category->findData(existing->categoryId));
        }
    }

    void setPassword(const QString& pw) { m_password->setText(pw); }

    QString service() const { return m_service->text().trimmed(); }
    QString login() const { return m_login->text(); }
    QString password() const { return m_password->text(); }
    int categoryId() const { return m_category->currentData().toInt(); }

private:
    QByteArray m_key;
    QLineEdit* m_service = nullptr;
    QLineEdit* m_login = nullptr;
    QLineEdit* m_password = nullptr;
    QComboBox* m_category = nullptr;
};

//Главное окно 

MainWindow::MainWindow(const QByteArray& key, Database* db, QWidget* parent)
    : QMainWindow(parent), m_key(key), m_db(db) {
    setWindowTitle("Пароли");
    setMinimumSize(880, 580);
    resize(960, 640);

    auto* central = new QWidget;
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(28, 22, 28, 22);
    root->setSpacing(14);

    // Заголовок + поиск
    auto* header = new QHBoxLayout;
    auto* title = new QLabel("Пароли");
    title->setStyleSheet("font-size: 30px; font-weight: 700;");
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Поиск по сервису");
    m_search->setFixedWidth(280);
    m_category = new QComboBox;
    m_category->setFixedWidth(180);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::applyFilter);
    connect(m_category, &QComboBox::currentIndexChanged, this, &MainWindow::applyFilter);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_category);
    header->addWidget(m_search);
    root->addLayout(header);

    // Таблица
    m_table = new QTableWidget;
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({"Сервис", "Логин", "Категория", "Обновлено"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(44);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { viewRecord(); });
    root->addWidget(m_table, 1);

    // Кнопки
    auto* row1 = new QHBoxLayout;
    auto* bAdd = new QPushButton("Добавить");
    auto* bEdit = new QPushButton("Редактировать");
    auto* bDel = new QPushButton("Удалить");
    bDel->setProperty("class", "danger");
    auto* bView = new QPushButton("Показать пароль");
    bView->setProperty("class", "ghost");
    row1->addWidget(bAdd);
    row1->addWidget(bEdit);
    row1->addWidget(bView);
    row1->addWidget(bDel);
    row1->addStretch();
    auto* bGen = new QPushButton("Генератор");
    bGen->setProperty("class", "ghost");
    row1->addWidget(bGen);
    root->addLayout(row1);

    auto* row2 = new QHBoxLayout;
    auto* bBackup = new QPushButton("Резервная копия");
    bBackup->setProperty("class", "ghost");
    auto* bRestore = new QPushButton("Восстановить");
    bRestore->setProperty("class", "ghost");
    auto* bExit = new QPushButton("Выйти");
    bExit->setProperty("class", "ghost");
    row2->addWidget(bBackup);
    row2->addWidget(bRestore);
    row2->addStretch();
    row2->addWidget(bExit);
    root->addLayout(row2);

    setCentralWidget(central);

    connect(bAdd, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(bEdit, &QPushButton::clicked, this, &MainWindow::editRecord);
    connect(bDel, &QPushButton::clicked, this, &MainWindow::deleteRecord);
    connect(bView, &QPushButton::clicked, this, &MainWindow::viewRecord);
    connect(bGen, &QPushButton::clicked, this, &MainWindow::openGenerator);
    connect(bBackup, &QPushButton::clicked, this, &MainWindow::saveBackup);
    connect(bRestore, &QPushButton::clicked, this, &MainWindow::restoreBackup);
    connect(bExit, &QPushButton::clicked, this, &QWidget::close);

    refresh();
}

MainWindow::~MainWindow() {
    // Очистка ключа в памяти
    m_key.fill('\0');
}

QString MainWindow::categoryName(int id) const {
    for (const auto& c : m_categories)
        if (c.first == id) return c.second;
    return QString();
}

int MainWindow::selectedId() const {
    int row = m_table->currentRow();
    if (row < 0 || row >= m_records.size()) return -1;
    
    QTableWidgetItem* item = m_table->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void MainWindow::refresh() {
    QString err;
    if (!m_db->loadRecords(m_records, err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }
    if (!m_db->loadCategories(m_categories, err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }
    
    QString current = m_category->currentData().isValid()
                          ? m_category->currentData().toString() : QString();
    m_category->blockSignals(true);
    m_category->clear();
    m_category->addItem("Все категории", "all");
    m_category->addItem("Без категории", "-1");
    for (const auto& c : m_categories)
        m_category->addItem(c.second, QString::number(c.first));
    if (current == "all" || current.isEmpty())
        m_category->setCurrentIndex(0);
    else {
        int idx = m_category->findData(current);
        m_category->setCurrentIndex(idx < 0 ? 0 : idx);
    }
    m_category->blockSignals(false);
    applyFilter();
}

void MainWindow::applyFilter() {
    QString query = m_search->text().trimmed().toLower();
    QString cat = m_category->currentData().isValid()
                      ? m_category->currentData().toString() : QString("all");

    m_table->setRowCount(0);
    int row = 0;
    for (const PasswordRecord& r : m_records) {
        if (!query.isEmpty() && !r.service.toLower().contains(query))
            continue;
        if (cat != "all" && cat != QString::number(r.categoryId))
            continue;
        m_table->insertRow(row);
        auto* it0 = new QTableWidgetItem(r.service);
        it0->setData(Qt::UserRole, r.id);
        m_table->setItem(row, 0, it0);
        m_table->setItem(row, 1, new QTableWidgetItem(r.login));
        m_table->setItem(row, 2, new QTableWidgetItem(r.category.isEmpty() ? "—" : r.category));
        m_table->setItem(row, 3, new QTableWidgetItem(r.updatedAt));
        ++row;
    }
    if (m_table->rowCount() == 0) {
        m_table->insertRow(0);
        m_table->setItem(0, 0, new QTableWidgetItem("Ничего не найдено"));
    }
}

void MainWindow::addRecord() {
    RecordDialog dlg(m_key, m_categories, this);
    if (dlg.exec() != QDialog::Accepted) return;
    QString err;
    QString enc = Crypto::encryptToBase64(m_key, dlg.password());
    if (!m_db->insertRecord(dlg.service(), dlg.login(), enc, dlg.categoryId(), err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }
    refresh();
}

void MainWindow::editRecord() {
    int id = selectedId();
    if (id < 0) {
        QMessageBox::information(this, "Пароли", "Выберите запись в списке.");
        return;
    }
    const PasswordRecord* found = nullptr;
    for (const PasswordRecord& r : m_records)
        if (r.id == id) { found = &r; break; }
    if (!found) return;
    RecordDialog dlg(m_key, m_categories, this, found);
    
    QString pw;
    if (Crypto::decryptFromBase64(m_key, found->passwordEnc, pw))
        dlg.setPassword(pw);
    if (dlg.exec() != QDialog::Accepted) return;
    QString err;
    QString enc = Crypto::encryptToBase64(m_key, dlg.password());
    if (!m_db->updateRecord(id, dlg.service(), dlg.login(), enc, dlg.categoryId(), err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }
    refresh();
}

void MainWindow::deleteRecord() {
    int id = selectedId();
    if (id < 0) {
        QMessageBox::information(this, "Пароли", "Выберите запись в списке.");
        return;
    }
    auto answer = QMessageBox::question(this, "Пароли",
                                        "Удалить выбранную запись?\nДействие необратимо.");
    if (answer != QMessageBox::Yes) return;
    QString err;
    if (!m_db->deleteRecord(id, err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }
    refresh();
}

void MainWindow::viewRecord() {
    int id = selectedId();
    if (id < 0) {
        QMessageBox::information(this, "Пароли", "Выберите запись в списке.");
        return;
    }
    for (const PasswordRecord& r : m_records) {
        if (r.id != id) continue;
        QString pw;
        if (!Crypto::decryptFromBase64(m_key, r.passwordEnc, pw)) {
            QMessageBox::critical(this, "Ошибка", "Не удалось расшифровать пароль.");
            return;
        }
        QDialog dlg(this);
        dlg.setWindowTitle(r.service);
        dlg.setFixedSize(420, 320);
        auto* layout = new QVBoxLayout(&dlg);
        layout->setContentsMargins(28, 24, 28, 24);
        layout->setSpacing(12);
        auto* title = new QLabel(r.service);
        title->setStyleSheet("font-size: 22px; font-weight: 700;");
        layout->addWidget(title);
        auto* loginL = new QLabel("Логин: " + r.login);
        loginL->setStyleSheet("color: #d8d8dc;");
        auto* pwLabel = new QLabel("••••••••••");
        pwLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        pwLabel->setStyleSheet("font-size: 18px; font-weight: 600; letter-spacing: 2px;");
        layout->addWidget(loginL);
        layout->addWidget(new QLabel("Пароль"));
        layout->addWidget(pwLabel);
        auto* show = new QCheckBox("Показать пароль");
        connect(show, &QCheckBox::toggled, this, [pwLabel, pw](bool on) {
            pwLabel->setText(on ? pw : "••••••••••");
        });
        layout->addWidget(show);
        auto* copy = new QPushButton("Копировать пароль");
        connect(copy, &QPushButton::clicked, this, [pw] {
            QGuiApplication::clipboard()->setText(pw);
        });
        layout->addWidget(copy);
        layout->addWidget(new QLabel("Обновлено: " + r.updatedAt));
        auto* close = new QPushButton("Закрыть");
        connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
        layout->addWidget(close);
        dlg.exec();
        return;
    }
}

void MainWindow::openGenerator() {
    GeneratorDialog dlg(this);
    dlg.exec();
}

void MainWindow::saveBackup() {
    QString path = QFileDialog::getSaveFileName(this, "Сохранить резервную копию",
                                                "backup.pmbak",
                                                "Резервная копия (*.pmbak)");
    if (path.isEmpty()) return;

    QJsonObject root;
    root["app"] = "PasswordManager";
    root["version"] = 1;
    root["exported_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    QJsonArray recs;
    for (const PasswordRecord& r : m_records) {
        QString pw;
        if (!Crypto::decryptFromBase64(m_key, r.passwordEnc, pw)) continue;
        QJsonObject o;
        o["service"] = r.service;
        o["login"] = r.login;
        o["password"] = pw;
        o["category"] = r.category;
        o["updated_at"] = r.updatedAt;
        recs.append(o);
    }
    root["records"] = recs;
    QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    // Файл копии шифруется тем же ключом мастер-пароля
    QString enc = Crypto::encryptToBase64(m_key, QString::fromUtf8(json));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать файл: " + f.errorString());
        return;
    }
    f.write(QString("PMBK1:%1").arg(enc).toUtf8());
    f.close();
    QMessageBox::information(this, "Резервная копия",
                             QString("Сохранено записей: %1\nФайл зашифрован мастер-паролем.")
                                 .arg(recs.size()));
}

void MainWindow::restoreBackup() {
    QString path = QFileDialog::getOpenFileName(this, "Восстановить резервную копию",
                                                QString(), "Резервная копия (*.pmbak)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }
    QString content = QString::fromUtf8(f.readAll());
    if (!content.startsWith("PMBK1:")) {
        QMessageBox::critical(this, "Ошибка", "Неверный формат файла резервной копии.");
        return;
    }
    QString jsonStr;
    if (!Crypto::decryptFromBase64(m_key, content.mid(6), jsonStr)) {
        QMessageBox::critical(this, "Ошибка",
                              "Не удалось расшифровать копию.\nВозможно, файл создан другим мастер-паролем.");
        return;
    }
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (!doc.isObject()) {
        QMessageBox::critical(this, "Ошибка", "Повреждённые данные в файле копии.");
        return;
    }
    QJsonArray recs = doc.object()["records"].toArray();
    int inserted = 0, updated = 0;
    QString err;
    for (const QJsonValue& v : recs) {
        QJsonObject o = v.toObject();
        QString service = o["service"].toString();
        QString login = o["login"].toString();
        QString password = o["password"].toString();
        QString catName = o["category"].toString();
        int catId = -1;
        for (const auto& c : m_categories)
            if (c.second == catName) { catId = c.first; break; }
        QString enc = Crypto::encryptToBase64(m_key, password);
        bool exists = false;
        for (const PasswordRecord& r : m_records) {
            if (r.service == service && r.login == login) {
                m_db->updateRecord(r.id, service, login, enc, catId, err);
                ++updated;
                exists = true;
                break;
            }
        }
        if (!exists) {
            m_db->insertRecord(service, login, enc, catId, err);
            ++inserted;
        }
    }
    refresh();
    QMessageBox::information(this, "Восстановление",
                             QString("Добавлено: %1\nОбновлено: %2").arg(inserted).arg(updated));
}
