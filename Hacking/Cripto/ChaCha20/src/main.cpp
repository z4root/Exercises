#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

// Función auxiliar para rotar bits a la izquierda
// (Crucial para el Quarter Round)
// v << n: desplaza los bits hacia la izquierda.
// v >> (32 - n): recupera los bits que salieron por la izquierda y los coloca
// al final.
uint32_t rotl(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }

// La operación básica: Quarter Round
// Esta es la "mezcladora" que mencionamos antes.
// Modifica los 4 valores pasados por referencia.
void quarter_round(uint32_t &a, uint32_t &b, uint32_t &c, uint32_t &d) {
  a += b;          // sum acarrea bits y propaga
  d ^= a;          // xor  1 0 =1 ; 1 1 = 0 ; 0 0 =0
  d = rotl(d, 16); // rotation 1001101  => r3: => 1101001
  // cout << "Rotacion 16" << d << endl;
  //
  c += d;
  b ^= c;
  b = rotl(b, 12);
  // cout << "Rotacion 12" << b << endl;
  //
  a += b;
  d ^= a;
  d = rotl(d, 8);
  // cout << "Rotacion 8" << d << endl;
  //
  c += d;
  b ^= c;
  b = rotl(b, 7);
  // cout << "Rotacion 7" << b << endl;
  //
}

// Función que genera el bloque de 64 bytes (el keystream)
//
void chacha20_block(uint32_t out[16], uint32_t const key[8],
                    uint32_t const nonce[3], uint32_t counter) {
  uint32_t state[16];

  // 1. CONSTRUCCIÓN DE LA MATRIZ (Estado Inicial)
  // Constantes "expa nd 3 2-by te k"
  state[0] = 0x61707865; // expa
  state[1] = 0x3320646e;
  state[2] = 0x79622d32;
  state[3] = 0x6b206574;

  // La clave (8 palabras de 32 bits) 256

  for (int i = 0; i < 8; i++)
    state[4 + i] = key[i];

  // El contador y el nonce
  state[12] = counter;
  state[13] = nonce[0];
  state[14] = nonce[1];
  state[15] = nonce[2];

  // Guardamos una copia del estado inicial para la suma final
  uint32_t initial_state[16];

  for (int i = 0; i < 16; i++)
    initial_state[i] = state[i];
  ///--

  // 2. LAS 20 RONDAS (10 ciclos de Columnas + Diagonales)
  for (int i = 0; i < 10; i++) {
    // Rondas de Columnas
    quarter_round(state[0], state[4], state[8], state[12]);
    quarter_round(state[1], state[5], state[9], state[13]);
    quarter_round(state[2], state[6], state[10], state[14]);
    quarter_round(state[3], state[7], state[11], state[15]);

    // Rondas de Diagonales
    quarter_round(state[0], state[5], state[10], state[15]);
    quarter_round(state[1], state[6], state[11], state[12]);
    quarter_round(state[2], state[7], state[8], state[13]);
    quarter_round(state[3], state[4], state[9], state[14]);
  }

  // 3. SUMA FINAL
  // Sumamos el estado resultante con el estado inicial para hacer el proceso
  // irreversible
  for (int i = 0; i < 16; i++) {
    out[i] = state[i] + initial_state[i];
  }
}

// Función para encriptar y desencriptar (es la misma operación XOR)
string crypt(string text, uint32_t key[8], uint32_t nonce[3],
             uint32_t counter) {

  uint32_t block[16]; // 4x4
  string result = "";

  // Procesamos el texto en bloques de 64 bytes (16 palabras * 4 bytes)
  for (size_t i = 0; i < text.length(); i += 64) {

    // cout << "I-Inicio: " << i << endl;
    chacha20_block(block, key, nonce, counter++);

    uint8_t keystream[64];

    // Convertimos el bloque de 16 palabras de 32 bits a 64bytes
    for (int j = 0; j < 16; j++) {
      keystream[(j * 4) + 0] = (block[j] >> 0) & 0xFF;
      keystream[(j * 4) + 1] = (block[j] >> 8) & 0xFF;
      keystream[(j * 4) + 2] = (block[j] >> 16) & 0xFF;
      keystream[(j * 4) + 3] = (block[j] >> 24) & 0xFF;
    }

    // Operación XOR entre el texto y el keystream
    for (size_t j = 0; j < 64 && (i + j) < text.length(); j++) {
      // cout << "Letrar a ser encriptada:  " << (char)text[i + j] << endl;
      result += (char)(text[i + j] ^ keystream[j]);
      // cout << "J: " << j << " And I: " << i << endl;
    }
  }
  return result;
}

int main() {

  uint32_t key[8] = {0xF0A8949A, 0x35AA066B, 0x14B2A1B6, 0x1FBA61B6,
                     0xA1234567, 0x89ABCDEF, 0x01234567, 0x89ABCDEF};

  uint32_t nonce[3] = {0x11223344, 0x55667788, 0x99AABBCC};
  string original = "Mensaje oculto y secreto";
  cout << "Texto Original: " << original << endl;

  // Encriptar
  string encrypted = crypt(original, key, nonce, 123);
  cout << "Texto Encriptado (Hex): ";

  for (unsigned char c : encrypted)
    cout << hex << setw(2) << setfill('0') << (int)c << " ";
  cout << dec << endl;

  // Desencriptar (usando la misma función)
  string decrypted = crypt(encrypted, key, nonce, 123);
  cout << "Texto Desencriptado: " << decrypted << endl;

  return 0;
}
