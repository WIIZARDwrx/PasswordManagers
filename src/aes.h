#ifndef AES_H
#define AES_H
// ============================================================
//  AES-256-CBC (PKCS#7) — собственная реализация без внешних
//  зависимостей. Соответствует FIPS-197 (проверено векторами
//  из приложения C стандарта) и NIST SP 800-38A.
// ============================================================
#include <cstdint>
#include <cstddef>
#include <vector>

class Aes256Cbc {
public:
    static void init();

    static std::vector<uint8_t> pkcs7Pad(const std::vector<uint8_t>& in);
    static bool pkcs7Unpad(const std::vector<uint8_t>& in, std::vector<uint8_t>& out);

    static void encryptBlock(const uint8_t key[32], const uint8_t in[16], uint8_t out[16]);
    static void decryptBlock(const uint8_t key[32], const uint8_t in[16], uint8_t out[16]);

    static std::vector<uint8_t> encryptCbc(const uint8_t key[32], const uint8_t iv[16],
                                           const std::vector<uint8_t>& plaintext);
    static bool decryptCbc(const uint8_t key[32], const uint8_t iv[16],
                           const std::vector<uint8_t>& ciphertext,
                           std::vector<uint8_t>& plaintext);
};

#endif // AES_H
