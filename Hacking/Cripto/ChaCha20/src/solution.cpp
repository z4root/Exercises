#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

uint32_t rotl(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }

void quarter_round(uint32_t &a, uint32_t &b, uint32_t &c, uint32_t &d) {
  a += b;
  d ^= a;
  d = rotl(d, 16);

  c += d;
  d ^= b;
  b = rotl(b, 12);

  a += b;
  d ^= a;
  d = rotl(d, 8);

  c += d;
  d ^= b;
  b = rotl(b, 7);
}

void chacha20_block(uint32_t out[16], uint32_t const key[8],
                    uint32_t const nonce[3], uint32_t counter) {

  uint32_t state[16];
  state[0] = 0x61707865;
  state[1] = 0x3320646e;
  state[2] = 0x79622d32;
  state[3] = 0x6b206574;

  for (int i = 0; i < 8; i++)
    state[4 + i] = key[i];

  state[12] = counter;
  state[13] = nonce[0];
  state[14] = nonce[1];
  state[15] = nonce[2];

  uint32_t initial_state[16];

  for (int i = 0; i < 16; i++) {
    initial_state[i] = state[i];
  }

  for (int i = 0; i < 10; i++) {
    quarter_round(state[0], state[4], state[8], state[12]);
    quarter_round(state[1], state[5], state[9], state[13]);
    quarter_round(state[2], state[6], state[10], state[14]);
    quarter_round(state[3], state[7], state[11], state[15]);

    quarter_round(state[0], state[5], state[10], state[15]);
    quarter_round(state[1], state[6], state[11], state[12]);
    quarter_round(state[2], state[7], state[8], state[13]);
    quarter_round(state[3], state[4], state[9], state[14]);
  }

  for (int i = 0; i < 16; i++) {
    out[i] = state[i] + initial_state[i];
  }
}

string crypt(string text, uint32_t key[8], uint32_t nonce[3],
             uint32_t counter) {
  uint32_t block[16];
  string result = "";

  for (size_t i = 0; i < text.length(); i += 64) {

    chacha20_block(block, key, nonce, counter++);
    uint8_t keystream[64];

    for (int j = 0; j < 16; j++) {
      keystream[(j * 4) + 0] = (block[j] >> 0) & 0xFF;
      keystream[(j * 4) + 1] = (block[j] >> 8) & 0xFF;
      keystream[(j * 4) + 2] = (block[j] >> 16) & 0xFF;
      keystream[(j * 4) + 3] = (block[j] >> 24) & 0xFF;
    }

    for (size_t j = 0; j < 64 && (i + j) < text.length(); j++) {
      result += (char)text[i + j] ^ keystream[j];
    }
  }

  return result;
}

int main() {

  uint32_t key[8] = {0xF0A8949A, 0x35AA066B, 0x14B2A1B6, 0x1FBA61B6,
                     0xA1234567, 0x89ABCDEF, 0x01234567, 0x89ABCDEF};
  uint32_t nonce[3] = {0x11223344, 0x55667788, 0x99AABBCC};

  string text = "Holla como vas ? ";
  string encrypted = crypt(text, key, nonce, 123);

  cout << "Texto Encriptado (Hex): ";

  for (unsigned char c : encrypted)
    cout << hex << setw(2) << setfill('0') << (int)c << " ";
  cout << endl;

  string decrypted = crypt(encrypted, key, nonce, 123);
  cout << "Texto Desencriptado: " << decrypted << endl;

  return 0;
}
