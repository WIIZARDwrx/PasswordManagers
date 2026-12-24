#include "crypto.h"
#include "aes.h"
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <cstring>

QByteArray Crypto::randomBytes(int n) {
    QByteArray out;
    out.resize(n);
    QRandomGenerator* rnd = QRandomGenerator::system();
    for (int i = 0; i < n; ++i)
        out[i] = (char)rnd->bounded(256);
    return out;
}

QByteArray Crypto::pbkdf2Sha256(const QByteArray& password,
                                const QByteArray& salt,
                                int iterations, int dkLen) {
    QByteArray result;
    quint32 blockIndex = 1;
    while (result.size() < dkLen) {
        QByteArray idx(4, 0);
        idx[0] = (char)((blockIndex >> 24) & 0xFF);
        idx[1] = (char)((blockIndex >> 16) & 0xFF);
        idx[2] = (char)((blockIndex >> 8) & 0xFF);
        idx[3] = (char)(blockIndex & 0xFF);

        // U1 = HMAC-SHA256(password, salt || INT_32_BE(blockIndex))
        QByteArray u = QMessageAuthenticationCode::hash(salt + idx, password,
                                                        QCryptographicHash::Sha256);
        QByteArray t = u;
        for (int i = 1; i < iterations; ++i) {
            u = QMessageAuthenticationCode::hash(u, password, QCryptographicHash::Sha256);
            for (int j = 0; j < (int)t.size(); ++j)
                t[j] = (char)((uchar)t[j] ^ (uchar)u[j]);
        }
        result += t;
        ++blockIndex;
    }
    return result.left(dkLen);
}

QByteArray Crypto::deriveKey(const QString& masterPassword, const QByteArray& salt) {
    return pbkdf2Sha256(masterPassword.toUtf8(), salt, PBKDF2_ITERATIONS, 32);
}

bool Crypto::constantTimeEquals(const QByteArray& a, const QByteArray& b) {
    if (a.size() != b.size()) return false;
    uchar diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= (uchar)a[i] ^ (uchar)b[i];
    return diff == 0;
}

QString Crypto::encryptToBase64(const QByteArray& key, const QString& plaintext) {
    QByteArray data = plaintext.toUtf8();
    std::vector<uint8_t> pt(data.constBegin(), data.constEnd());
    QByteArray ivBa = randomBytes(16);
    uint8_t iv[16];
    std::memcpy(iv, ivBa.constData(), 16);
    std::vector<uint8_t> ct = Aes256Cbc::encryptCbc((const uint8_t*)key.constData(), iv, pt);
    QByteArray out = ivBa + QByteArray((const char*)ct.data(), (int)ct.size());
    return QString::fromLatin1(out.toBase64());
}

bool Crypto::decryptFromBase64(const QByteArray& key, const QString& stored, QString& plaintext) {
    QByteArray raw = QByteArray::fromBase64(stored.toLatin1());
    if (raw.size() <= 16) return false;
    QByteArray ivBa = raw.left(16);
    QByteArray ctBa = raw.mid(16);
    std::vector<uint8_t> ct(ctBa.constBegin(), ctBa.constEnd());
    uint8_t iv[16];
    std::memcpy(iv, ivBa.constData(), 16);
    std::vector<uint8_t> pt;
    if (!Aes256Cbc::decryptCbc((const uint8_t*)key.constData(), iv, ct, pt))
        return false;
    plaintext = QString::fromUtf8((const char*)pt.data(), (int)pt.size());
    return true;
}

QString Crypto::toHex(const QByteArray& data) {
    return QString::fromLatin1(data.toHex());
}

QByteArray Crypto::fromHex(const QString& hex) {
    return QByteArray::fromHex(hex.toLatin1());
}
