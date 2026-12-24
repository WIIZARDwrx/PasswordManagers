
#include "aes.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

static std::vector<uint8_t> hexToBytes(const std::string& h) {
    std::vector<uint8_t> out;
    for (size_t i = 0; i + 1 < h.size(); i += 2)
        out.push_back((uint8_t)std::stoul(h.substr(i, 2), nullptr, 16));
    return out;
}
static std::string bytesToHex(const std::vector<uint8_t>& b) {
    char buf[3]; std::string s;
    for (uint8_t x : b) { std::sprintf(buf, "%02x", x); s += buf; }
    return s;
}

int main(int argc, char** argv) {
    int failed = 0;
    // Вектор NIST FIPS-197, приложение C.3 (AES-256, один блок)
    auto key = hexToBytes("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");
    auto pt  = hexToBytes("00112233445566778899aabbccddeeff");
    auto ct  = hexToBytes("8ea2b7ca516745bfeafc49904b496089");
    uint8_t out[16];
    Aes256Cbc::encryptBlock(key.data(), pt.data(), out);
    if (memcmp(out, ct.data(), 16) == 0) printf("[OK]  NIST C.3 AES-256 encrypt\n");
    else { printf("[FAIL] NIST C.3 AES-256 encrypt\n"); ++failed; }
    uint8_t back[16];
    Aes256Cbc::decryptBlock(key.data(), out, back);
    if (memcmp(back, pt.data(), 16) == 0) printf("[OK]  NIST C.3 AES-256 decrypt\n");
    else { printf("[FAIL] NIST C.3 AES-256 decrypt\n"); ++failed; }

    // CBC roundtrip + PKCS7
    uint8_t k2[32], iv[16];
    for (int i = 0; i < 32; ++i) k2[i] = (uint8_t)i;
    for (int i = 0; i < 16; ++i) iv[i] = (uint8_t)(0xA0 + i);
    for (int len : {1, 15, 16, 17, 100, 1000}) {
        std::vector<uint8_t> data;
        for (int i = 0; i < len; ++i) data.push_back((uint8_t)((i * 37 + 11) % 256));
        auto enc = Aes256Cbc::encryptCbc(k2, iv, data);
        std::vector<uint8_t> dec;
        bool ok = Aes256Cbc::decryptCbc(k2, iv, enc, dec);
        if (ok && dec == data) printf("[OK]  CBC roundtrip len=%d\n", len);
        else { printf("[FAIL] CBC roundtrip len=%d\n", len); ++failed; }
    }
    auto enc2 = Aes256Cbc::encryptCbc(k2, iv, std::vector<uint8_t>{'h','i'});
    enc2[0] ^= 0xFF;
    std::vector<uint8_t> dec2;
    bool bad = Aes256Cbc::decryptCbc(k2, iv, enc2, dec2);
    if (!bad) printf("[OK]  Damaged ciphertext rejected\n");
    else printf("[WARN] Damaged ciphertext accepted (padding collision) — допустимо\n");
    printf(failed == 0 ? "ALL TESTS PASSED\n" : "TESTS FAILED: %d\n", failed);
    return failed;
}
