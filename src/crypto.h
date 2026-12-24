#ifndef CRYPTO_H
#define CRYPTO_H
// ============================================================
//  Криптографические операции уровня приложения:
//  PBKDF2-HMAC-SHA256 (вывод ключа из мастер-пароля),
//  шифрование/расшифрование строк AES-256-CBC (base64),
//  криптостойкие случайные байты, сравнение в постоянном времени.
// ============================================================
#include <QString>
#include <QByteArray>

class Crypto {
public:
    static const int PBKDF2_ITERATIONS = 200000;

    static QByteArray randomBytes(int n);

    // PBKDF2-HMAC-SHA256 (RFC 2898)
    static QByteArray pbkdf2Sha256(const QByteArray& password,
                                   const QByteArray& salt,
                                   int iterations, int dkLen);

    // Ключ шифрования записей = PBKDF2(мастер-пароль, kdfSalt, 32 байта)
    static QByteArray deriveKey(const QString& masterPassword, const QByteArray& salt);

    // Сравнение без утечки через время выполнения (защита от тайминг-атак)
    static bool constantTimeEquals(const QByteArray& a, const QByteArray& b);

    // base64(IV(16) || AES-256-CBC(PKCS7(plaintext), key))
    static QString encryptToBase64(const QByteArray& key, const QString& plaintext);
    static bool decryptFromBase64(const QByteArray& key, const QString& stored, QString& plaintext);

    static QString toHex(const QByteArray& data);
    static QByteArray fromHex(const QString& hex);
};

#endif // CRYPTO_H
