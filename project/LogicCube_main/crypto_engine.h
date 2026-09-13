#pragma once

#include <stdint.h>
#include <string.h>

namespace LogicCubeCrypto {

constexpr uint8_t kPlainLength = 8;
constexpr uint8_t kMaxCipherLength = 16;

struct Result {
  uint8_t cipher[kMaxCipherLength] = {0};
  uint8_t cipherLength = 0;
  char recovered[kPlainLength + 1] = {0};
  bool verified = false;
};

static inline uint32_t rol32(uint32_t value, uint8_t amount) {
  amount &= 31;
  return amount ? (value << amount) | (value >> (32 - amount)) : value;
}

static inline uint32_t ror32(uint32_t value, uint8_t amount) {
  amount &= 31;
  return amount ? (value >> amount) | (value << (32 - amount)) : value;
}

static inline uint32_t load32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void store32(uint8_t *p, uint32_t value) {
  p[0] = (uint8_t)value;
  p[1] = (uint8_t)(value >> 8);
  p[2] = (uint8_t)(value >> 16);
  p[3] = (uint8_t)(value >> 24);
}

static inline uint8_t normalizeKeySlot(uint8_t slot) {
  return slot < 3 ? slot : 0;
}

static inline const uint8_t *keyBytes(uint8_t slot) {
  static const uint8_t keys[3][16] = {
    {'W','E','A','K','K','E','Y','0','W','E','A','K','K','E','Y','0'},
    {'L','O','G','I','C','C','U','B','E','K','E','Y','A','0','1','!'},
    {'C','L','A','S','S','R','O','O','M','K','E','Y','B','0','2','!'}
  };
  return keys[normalizeKeySlot(slot)];
}

static inline uint8_t caesarShift(uint8_t slot) {
  static const uint8_t shifts[3] = {3, 7, 13};
  return shifts[normalizeKeySlot(slot)];
}

static inline const char *vigenereKey(uint8_t slot) {
  static const char *keys[3] = {"A", "LOGIC", "CUBE"};
  return keys[normalizeKeySlot(slot)];
}

static inline char shiftChar(char value, int shift) {
  if (value >= 'A' && value <= 'Z') {
    int offset = (value - 'A' + shift) % 26;
    if (offset < 0) offset += 26;
    return (char)('A' + offset);
  }
  if (value >= '0' && value <= '9') {
    int offset = (value - '0' + shift) % 10;
    if (offset < 0) offset += 10;
    return (char)('0' + offset);
  }
  return value;
}

static inline void xteaEncrypt(uint32_t &left, uint32_t &right,
                               const uint32_t key[4]) {
  uint32_t sum = 0;
  constexpr uint32_t delta = 0x9E3779B9UL;
  for (uint8_t round = 0; round < 32; ++round) {
    left += (((right << 4) ^ (right >> 5)) + right) ^
            (sum + key[sum & 3]);
    sum += delta;
    right += (((left << 4) ^ (left >> 5)) + left) ^
             (sum + key[(sum >> 11) & 3]);
  }
}

static inline void xteaDecrypt(uint32_t &left, uint32_t &right,
                               const uint32_t key[4]) {
  constexpr uint32_t delta = 0x9E3779B9UL;
  uint32_t sum = delta * 32UL;
  for (uint8_t round = 0; round < 32; ++round) {
    right -= (((left << 4) ^ (left >> 5)) + left) ^
             (sum + key[(sum >> 11) & 3]);
    sum -= delta;
    left -= (((right << 4) ^ (right >> 5)) + right) ^
            (sum + key[sum & 3]);
  }
}

static inline void speckExpand(const uint32_t key[4], uint32_t roundKey[27]) {
  uint32_t l[29] = {key[1], key[2], key[3]};
  roundKey[0] = key[0];
  for (uint8_t i = 0; i < 26; ++i) {
    l[i + 3] = (ror32(l[i], 8) + roundKey[i]) ^ i;
    roundKey[i + 1] = rol32(roundKey[i], 3) ^ l[i + 3];
  }
}

static inline void speckEncrypt(uint32_t &x, uint32_t &y,
                                const uint32_t roundKey[27]) {
  for (uint8_t i = 0; i < 27; ++i) {
    x = (ror32(x, 8) + y) ^ roundKey[i];
    y = rol32(y, 3) ^ x;
  }
}

static inline void speckDecrypt(uint32_t &x, uint32_t &y,
                                const uint32_t roundKey[27]) {
  for (int i = 26; i >= 0; --i) {
    y = ror32(y ^ x, 3);
    x = rol32((x ^ roundKey[i]) - y, 8);
  }
}

static inline void leaExpand(const uint32_t key[4], uint32_t rk[24][6]) {
  static const uint32_t delta[4] = {
    0xC3EFE9DBUL, 0x44626B02UL, 0x79E27C8AUL, 0x78DF30ECUL
  };
  uint32_t t[4] = {key[0], key[1], key[2], key[3]};
  for (uint8_t i = 0; i < 24; ++i) {
    const uint32_t d = delta[i & 3];
    t[0] = rol32(t[0] + rol32(d, i), 1);
    t[1] = rol32(t[1] + rol32(d, i + 1), 3);
    t[2] = rol32(t[2] + rol32(d, i + 2), 6);
    t[3] = rol32(t[3] + rol32(d, i + 3), 11);
    rk[i][0] = t[0]; rk[i][1] = t[1]; rk[i][2] = t[2];
    rk[i][3] = t[1]; rk[i][4] = t[3]; rk[i][5] = t[1];
  }
}

static inline void leaEncrypt(uint32_t block[4], const uint32_t rk[24][6]) {
  for (uint8_t i = 0; i < 24; ++i) {
    const uint32_t old0 = block[0];
    const uint32_t old1 = block[1];
    const uint32_t old2 = block[2];
    const uint32_t old3 = block[3];
    block[0] = rol32((old0 ^ rk[i][0]) + (old1 ^ rk[i][1]), 9);
    block[1] = ror32((old1 ^ rk[i][2]) + (old2 ^ rk[i][3]), 5);
    block[2] = ror32((old2 ^ rk[i][4]) + (old3 ^ rk[i][5]), 3);
    block[3] = old0;
  }
}

static inline void leaDecrypt(uint32_t block[4], const uint32_t rk[24][6]) {
  for (int i = 23; i >= 0; --i) {
    const uint32_t old0 = block[3];
    const uint32_t old1 = (ror32(block[0], 9) - (old0 ^ rk[i][0])) ^ rk[i][1];
    const uint32_t old2 = (rol32(block[1], 5) - (old1 ^ rk[i][2])) ^ rk[i][3];
    const uint32_t old3 = (rol32(block[2], 3) - (old2 ^ rk[i][4])) ^ rk[i][5];
    block[0] = old0; block[1] = old1; block[2] = old2; block[3] = old3;
  }
}

static inline bool run(uint8_t algorithm, const char plain[kPlainLength + 1],
                       uint8_t keySlot, Result &result) {
  result = Result();
  if (algorithm < 1 || algorithm > 6) return false;

  uint8_t input[kMaxCipherLength] = {0};
  uint8_t recovered[kMaxCipherLength] = {0};
  memcpy(input, plain, kPlainLength);
  const uint8_t *key = keyBytes(keySlot);

  if (algorithm == 1) {
    const uint8_t shift = caesarShift(keySlot);
    for (uint8_t i = 0; i < kPlainLength; ++i) {
      result.cipher[i] = (uint8_t)shiftChar((char)input[i], shift);
      recovered[i] = (uint8_t)shiftChar((char)result.cipher[i], -shift);
    }
    result.cipherLength = kPlainLength;
  } else if (algorithm == 2) {
    const char *word = vigenereKey(keySlot);
    const uint8_t wordLength = (uint8_t)strlen(word);
    for (uint8_t i = 0; i < kPlainLength; ++i) {
      const uint8_t shift = (uint8_t)(word[i % wordLength] - 'A');
      result.cipher[i] = (uint8_t)shiftChar((char)input[i], shift);
      recovered[i] = (uint8_t)shiftChar((char)result.cipher[i], -shift);
    }
    result.cipherLength = kPlainLength;
  } else if (algorithm == 3) {
    for (uint8_t i = 0; i < kPlainLength; ++i) {
      result.cipher[i] = input[i] ^ key[i];
      recovered[i] = result.cipher[i] ^ key[i];
    }
    result.cipherLength = kPlainLength;
  } else {
    uint32_t keyWords[4];
    for (uint8_t i = 0; i < 4; ++i) keyWords[i] = load32(key + i * 4);

    if (algorithm == 4) {
      uint32_t left = load32(input), right = load32(input + 4);
      xteaEncrypt(left, right, keyWords);
      store32(result.cipher, left); store32(result.cipher + 4, right);
      xteaDecrypt(left, right, keyWords);
      store32(recovered, left); store32(recovered + 4, right);
      result.cipherLength = 8;
    } else if (algorithm == 5) {
      uint32_t roundKey[27];
      speckExpand(keyWords, roundKey);
      uint32_t x = load32(input), y = load32(input + 4);
      speckEncrypt(x, y, roundKey);
      store32(result.cipher, x); store32(result.cipher + 4, y);
      speckDecrypt(x, y, roundKey);
      store32(recovered, x); store32(recovered + 4, y);
      result.cipherLength = 8;
    } else {
      uint32_t roundKey[24][6];
      uint32_t block[4] = {load32(input), load32(input + 4), 0, 0};
      leaExpand(keyWords, roundKey);
      leaEncrypt(block, roundKey);
      for (uint8_t i = 0; i < 4; ++i) store32(result.cipher + i * 4, block[i]);
      leaDecrypt(block, roundKey);
      for (uint8_t i = 0; i < 4; ++i) store32(recovered + i * 4, block[i]);
      result.cipherLength = 16;
    }
  }

  memcpy(result.recovered, recovered, kPlainLength);
  result.recovered[kPlainLength] = '\0';
  result.verified = memcmp(recovered, input, kPlainLength) == 0;
  return true;
}

}  // namespace LogicCubeCrypto
