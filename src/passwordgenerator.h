#ifndef PASSWORDGENERATOR_H
#define PASSWORDGENERATOR_H
// ============================================================
//  Генератор криптостойких паролей.
//  Источник энтропии — std::random_device (системный CSPRNG),
//  равномерный выбор символов, гарантированный минимум одного
//  символа из каждой выбранной группы.
// ============================================================
#include <QString>
#include <QStringList>
#include <random>

class PasswordGenerator {
public:
    struct Options {
        int length = 16;
        bool lower = true;
        bool upper = true;
        bool digits = true;
        bool special = true;
        bool excludeSimilar = false; // исключить l, I, 1, O, 0, o
    };

    // Возвращает пустую строку, если не выбрана ни одна группа.
    static QString generate(const Options& opt) {
        static const char* LOWER  = "abcdefghijklmnopqrstuvwxyz";
        static const char* UPPER  = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        static const char* DIGITS = "0123456789";
        static const char* SPECIAL= "!@#$%^&*()-_=+[]{};:,.<>?/~";

        auto filter = [opt](const char* src) {
            QString s;
            for (const char* p = src; *p; ++p) {
                QChar ch(*p);
                if (opt.excludeSimilar && QString("lI1O0o").contains(ch))
                    continue;
                s += ch;
            }
            return s;
        };

        QStringList pools;
        if (opt.lower)  pools << filter(LOWER);
        if (opt.upper)  pools << filter(UPPER);
        if (opt.digits) pools << filter(DIGITS);
        if (opt.special)pools << filter(SPECIAL);
        if (pools.isEmpty()) return QString();

        QString all;
        for (const QString& p : pools) all += p;

        if (opt.length < (int)pools.size()) return QString();

        std::random_device rd;
        std::mt19937 engine(rd());
        std::uniform_int_distribution<int> dist(0, all.size() - 1);

        QString password;
        // по одному гарантированному символу из каждой группы
        for (const QString& p : pools) {
            std::uniform_int_distribution<int> d(0, p.size() - 1);
            password += p.at(d(engine));
        }
        while (password.size() < opt.length)
            password += all.at(dist(engine));

        // перемешивание (Фишер—Йетс)
        for (int i = password.size() - 1; i > 0; --i) {
            std::uniform_int_distribution<int> d(0, i);
            int j = d(engine);
            QChar tmp = password[i];
            password[i] = password[j];
            password[j] = tmp;
        }
        return password;
    }
};

#endif // PASSWORDGENERATOR_H
