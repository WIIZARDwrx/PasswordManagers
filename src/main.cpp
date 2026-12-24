#include <QApplication>
#include <QStyleFactory>
#include <QMessageBox>
#include <QTranslator>
#include "loginwindow.h"
#include "mainwindow.h"
#include "database.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("PasswordManager");
    app.setOrganizationName("PMLab");

    
    app.setStyleSheet(R"(
        * { font-family: 'Segoe UI', 'SF Pro Text', 'Roboto', sans-serif; }
        QMainWindow, QDialog { background-color: #0b0b0c; }
        QLabel { color: #f5f5f7; }
        QLineEdit, QSpinBox {
            background-color: #1c1c1e; color: #f5f5f7;
            border: 1px solid #2c2c2e; border-radius: 10px; padding: 10px 14px;
            selection-background-color: #48484a;
        }
        QLineEdit:focus, QSpinBox:focus { border: 1px solid #98989d; }
        QPushButton {
            background-color: #f5f5f7; color: #0b0b0c; border: none;
            border-radius: 10px; padding: 10px 20px; font-weight: 600;
        }
        QPushButton:hover { background-color: #d8d8dc; }
        QPushButton:pressed { background-color: #aeaeb2; }
        QPushButton[class='ghost'] {
            background-color: #1c1c1e; color: #f5f5f7; border: 1px solid #2c2c2e;
        }
        QPushButton[class='ghost']:hover { background-color: #2c2c2e; }
        QPushButton[class='danger'] {
            background-color: #1c1c1e; color: #ff453a; border: 1px solid #2c2c2e;
        }
        QPushButton[class='danger']:hover { background-color: #2c1c1e; }
        QComboBox {
            background-color: #1c1c1e; color: #f5f5f7;
            border: 1px solid #2c2c2e; border-radius: 10px; padding: 8px 12px;
        }
        QComboBox QAbstractItemView {
            background-color: #1c1c1e; color: #f5f5f7;
            selection-background-color: #2c2c2e; border: 1px solid #2c2c2e;
        }
        QTableWidget {
            background-color: transparent; color: #f5f5f7; border: none;
            gridline-color: transparent; alternate-background-color: #111113;
        }
        QTableWidget::item { padding: 10px; }
        QTableWidget::item:selected { background-color: #2c2c2e; color: #ffffff; }
        QHeaderView::section {
            background-color: #0b0b0c; color: #8e8e93; border: none;
            border-bottom: 1px solid #2c2c2e; padding: 8px; font-weight: 600;
        }
        QCheckBox { color: #d8d8dc; spacing: 8px; }
        QScrollBar:vertical { background: transparent; width: 8px; margin: 0; }
        QScrollBar::handle:vertical { background: #3a3a3c; border-radius: 4px; min-height: 30px; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
    )");

    Database db;
    QString err;
    if (!db.connect(err)) {
        QMessageBox::critical(nullptr, "Ошибка подключения",
                              "Не удалось подключиться к базе данных PostgreSQL:\n" + err +
                              "\n\nПроверьте, что сервер запущен и параметры в db.ini верны.");
        return 1;
    }
    if (!db.ensureSchema(err)) {
        QMessageBox::critical(nullptr, "Ошибка", err);
        return 1;
    }

    LoginWindow login(&db);
    if (login.exec() != QDialog::Accepted) return 0;

    MainWindow w(login.key(), &db);
    w.show();
    return app.exec();
}
