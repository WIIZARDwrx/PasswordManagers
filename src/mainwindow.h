#ifndef MAINWINDOW_H
#define MAINWINDOW_H
// ============================================================
//  Главное окно менеджера паролей.
//  Стиль — тёмный монохром (в духе приложения «Пароли» на iOS).
// ============================================================
#include <QMainWindow>
#include <QVector>
#include "database.h"

class QLineEdit;
class QComboBox;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(const QByteArray& key, Database* db, QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void refresh();
    void addRecord();
    void editRecord();
    void deleteRecord();
    void viewRecord();
    void openGenerator();
    void saveBackup();
    void restoreBackup();

private:
    int selectedId() const;
    void applyFilter();
    QString categoryName(int id) const;

    QByteArray m_key;
    Database* m_db = nullptr;
    QVector<PasswordRecord> m_records;
    QVector<QPair<int, QString>> m_categories;
    QLineEdit* m_search = nullptr;
    QComboBox* m_category = nullptr;
    QTableWidget* m_table = nullptr;
};
#endif // MAINWINDOW_H
