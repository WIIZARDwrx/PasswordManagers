#include "aes.h"
#include <cstring>

namespace {

uint8_t SBOX[256];
uint8_t INV_SBOX[256];
bool initialized = false;

inline uint8_t rotl(uint8_t x, int n) {
    return (uint8_t)(((x << n) | (x >> (8 - n))) & 0xFF);
}

inline uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (int i = 0; i < 8; ++i) {
        if (b & 1) p ^= a;
        bool hi = (a & 0x80) != 0;
        a <<= 1;
        if (hi) a ^= 0x1B;
        b >>= 1;
    }
    return p;
}

inline uint8_t gfInv(uint8_t a) {
    if (a == 0) return 0;
    for (int x = 1; x < 256; ++x)
        if (gmul(a, (uint8_t)x) == 1) return (uint8_t)x;
    return 0;
}

void buildTables() {
    
    for (int i = 0; i < 256; ++i) {
        uint8_t x = gfInv((uint8_t)i);
        uint8_t s = x ^ rotl(x, 1) ^ rotl(x, 2) ^ rotl(x, 3) ^ rotl(x, 4) ^ 0x63;
        SBOX[i] = s;
        INV_SBOX[s] = (uint8_t)i;
    }
    initialized = true;
}

inline uint8_t rconValue(int n) { // Rcon[n] = 2^(n-1) в GF(2^8)
    uint8_t x = 1;
    for (int i = 1; i < n; ++i) x = gmul(x, 2);
    return x;
}

void expandKey(const uint8_t key[32], uint8_t rk[15][16]) {
    uint8_t w[60][4];
    std::memcpy(w, key, 32);
    for (int i = 8; i < 60; ++i) {
        uint8_t t[4];
        std::memcpy(t, w[i - 1], 4);
        if (i % 8 == 0) {
            uint8_t tmp = t[0];
            t[0] = SBOX[t[1]] ^ rconValue(i / 8);
            t[1] = SBOX[t[2]];
            t[2] = SBOX[t[3]];
            t[3] = SBOX[tmp];
        } else if (i % 8 == 4) {
            for (int k = 0; k < 4; ++k) t[k] = SBOX[t[k]];
        }
        for (int k = 0; k < 4; ++k) w[i][k] = w[i - 8][k] ^ t[k];
    }
    
    for (int r = 0; r < 15; ++r)
        for (int c = 0; c < 4; ++c)
            for (int k = 0; k < 4; ++k)
                rk[r][c * 4 + k] = w[r * 4 + c][k];
}

inline void addRoundKey(uint8_t s[16], const uint8_t rk[16]) {
    for (int i = 0; i < 16; ++i) s[i] ^= rk[i];
}

inline void subBytes(uint8_t s[16]) {
    for (int i = 0; i < 16; ++i) s[i] = SBOX[s[i]];
}

inline void invSubBytes(uint8_t s[16]) {
    for (int i = 0; i < 16; ++i) s[i] = INV_SBOX[s[i]];
}

inline void shiftRows(uint8_t s[16]) {
    uint8_t t;
    t = s[1];  s[1] = s[5];   s[5] = s[9];  s[9] = s[13]; s[13] = t;
    t = s[2];  s[2] = s[10];  s[10] = t;
    t = s[6];  s[6] = s[14];  s[14] = t;
    t = s[15]; s[15] = s[11]; s[11] = s[7]; s[7] = s[3];  s[3] = t;
}

inline void invShiftRows(uint8_t s[16]) {
    uint8_t t;
    t = s[13]; s[13] = s[9];  s[9] = s[5];  s[5] = s[1];  s[1] = t;
    t = s[2];  s[2] = s[10];  s[10] = t;
    t = s[6];  s[6] = s[14];  s[14] = t;
    t = s[3];  s[3] = s[7];   s[7] = s[11]; s[11] = s[15]; s[15] = t;
}

inline void mixColumns(uint8_t s[16]) {
    for (int c = 0; c < 4; ++c) {
        uint8_t* p = s + 4 * c;
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        p[0] = (uint8_t)(gmul(a0, 2) ^ gmul(a1, 3) ^ a2 ^ a3);
        p[1] = (uint8_t)(a0 ^ gmul(a1, 2) ^ gmul(a2, 3) ^ a3);
        p[2] = (uint8_t)(a0 ^ a1 ^ gmul(a2, 2) ^ gmul(a3, 3));
        p[3] = (uint8_t)(gmul(a0, 3) ^ a1 ^ a2 ^ gmul(a3, 2));
    }
}

inline void invMixColumns(uint8_t s[16]) {
    for (int c = 0; c < 4; ++c) {
        uint8_t* p = s + 4 * c;
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        p[0] = (uint8_t)(gmul(a0, 0x0E) ^ gmul(a1, 0x0B) ^ gmul(a2, 0x0D) ^ gmul(a3, 0x09));
        p[1] = (uint8_t)(gmul(a0, 0x09) ^ gmul(a1, 0x0E) ^ gmul(a2, 0x0B) ^ gmul(a3, 0x0D));
        p[2] = (uint8_t)(gmul(a0, 0x0D) ^ gmul(a1, 0x09) ^ gmul(a2, 0x0E) ^ gmul(a3, 0x0B));
        p[3] = (uint8_t)(gmul(a0, 0x0B) ^ gmul(a1, 0x0D) ^ gmul(a2, 0x09) ^ gmul(a3, 0x0E));
    }
}

} 

void Aes256Cbc::init() {
    if (!initialized) buildTables();
}

std::vector<uint8_t> Aes256Cbc::pkcs7Pad(const std::vector<uint8_t>& in) {
    uint8_t pad = (uint8_t)(16 - (in.size() % 16));
    std::vector<uint8_t> out(in);
    out.insert(out.end(), pad, pad);
    return out;
}

bool Aes256Cbc::pkcs7Unpad(const std::vector<uint8_t>& in, std::vector<uint8_t>& out) {
    if (in.empty() || in.size() % 16 != 0) return false;
    uint8_t pad = in.back();
    if (pad < 1 || pad > 16) return false;
    for (size_t i = in.size() - pad; i < in.size(); ++i)
        if (in[i] != pad) return false;
    out.assign(in.begin(), in.end() - pad);
    return true;
}

void Aes256Cbc::encryptBlock(const uint8_t key[32], const uint8_t in[16], uint8_t out[16]) {
    init();
    uint8_t rk[15][16];
    expandKey(key, rk);
    uint8_t s[16];
    std::memcpy(s, in, 16);
    addRoundKey(s, rk[0]);
    for (int round = 1; round <= 13; ++round) {
        subBytes(s);
        shiftRows(s);
        mixColumns(s);
        addRoundKey(s, rk[round]);
    }
    subBytes(s);
    shiftRows(s);
    addRoundKey(s, rk[14]);
    std::memcpy(out, s, 16);
}

void Aes256Cbc::decryptBlock(const uint8_t key[32], const uint8_t in[16], uint8_t out[16]) {
    init();
    uint8_t rk[15][16];
    expandKey(key, rk);
    uint8_t s[16];
    std::memcpy(s, in, 16);
    addRoundKey(s, rk[14]);
    for (int round = 13; round >= 1; --round) {
        invShiftRows(s);
        invSubBytes(s);
        addRoundKey(s, rk[round]);
        invMixColumns(s);
    }
    invShiftRows(s);
    invSubBytes(s);
    addRoundKey(s, rk[0]);
    std::memcpy(out, s, 16);
}

std::vector<uint8_t> Aes256Cbc::encryptCbc(const uint8_t key[32], const uint8_t iv[16],
                                           const std::vector<uint8_t>& plaintext) {
    init();
    std::vector<uint8_t> data = pkcs7Pad(plaintext);
    std::vector<uint8_t> out;
    out.reserve(data.size());
    uint8_t chain[16];
    std::memcpy(chain, iv, 16);
    for (size_t off = 0; off < data.size(); off += 16) {
        uint8_t block[16];
        for (int i = 0; i < 16; ++i) block[i] = data[off + i] ^ chain[i];
        uint8_t enc[16];
        encryptBlock(key, block, enc);
        std::memcpy(chain, enc, 16);
        out.insert(out.end(), enc, enc + 16);
    }
    return out;
}

bool Aes256Cbc::decryptCbc(const uint8_t key[32], const uint8_t iv[16],
                           const std::vector<uint8_t>& ciphertext,
                           std::vector<uint8_t>& plaintext) {
    init();
    if (ciphertext.empty() || ciphertext.size() % 16 != 0) return false;
    std::vector<uint8_t> data;
    data.reserve(ciphertext.size());
    uint8_t chain[16];
    std::memcpy(chain, iv, 16);
    for (size_t off = 0; off < ciphertext.size(); off += 16) {
        uint8_t dec[16];
        decryptBlock(key, &ciphertext[off], dec);
        for (int i = 0; i < 16; ++i) data.push_back((uint8_t)(dec[i] ^ chain[i]));
        std::memcpy(chain, &ciphertext[off], 16);
    }
    return pkcs7Unpad(data, plaintext);
}
