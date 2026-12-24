#include "../include/blake2.h"
#include "blake2-kat.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  uint8_t key[BLAKE2S_KEYBYTES];
  uint8_t buf[BLAKE2_KAT_LENGTH];
  size_t i, step;
  int failures = 0;
  int total = 0;

  for (i = 0; i < BLAKE2S_KEYBYTES; ++i)
    key[i] = (uint8_t)i;

  for (i = 0; i < BLAKE2_KAT_LENGTH; ++i)
    buf[i] = (uint8_t)i;

  /* Test simple API */
  printf("BLAKE2s simple API ... ");
  fflush(stdout);
  {
    int simple_fail = 0;
    for (i = 0; i < BLAKE2_KAT_LENGTH; ++i) {
      uint8_t hash[BLAKE2S_OUTBYTES];
      blake2s(hash, BLAKE2S_OUTBYTES, buf, i, key, BLAKE2S_KEYBYTES);

      if (0 != memcmp(hash, blake2s_keyed_kat[i], BLAKE2S_OUTBYTES)) {
        simple_fail = 1;
        break;
      }
    }
    ++total;
    if (simple_fail) {
      printf("fail\n");
      ++failures;
    } else {
      printf("ok\n");
    }
  }

  /* Test streaming API */
  printf("BLAKE2s streaming API ... ");
  fflush(stdout);
  {
    int stream_fail = 0;
    for (step = 1; step < BLAKE2S_BLOCKBYTES && !stream_fail; ++step) {
      for (i = 0; i < BLAKE2_KAT_LENGTH; ++i) {
        uint8_t hash[BLAKE2S_OUTBYTES];
        blake2s_state S;
        uint8_t *p = buf;
        size_t mlen = i;
        int err = 0;

        if ((err = blake2s_init_key(&S, BLAKE2S_OUTBYTES, key, BLAKE2S_KEYBYTES)) < 0) {
          stream_fail = 1;
          break;
        }

        while (mlen >= step) {
          if ((err = blake2s_update(&S, p, step)) < 0) {
            stream_fail = 1;
            break;
          }
          mlen -= step;
          p += step;
        }
        if (stream_fail)
          break;

        if ((err = blake2s_update(&S, p, mlen)) < 0) {
          stream_fail = 1;
          break;
        }
        if ((err = blake2s_final(&S, hash, BLAKE2S_OUTBYTES)) < 0) {
          stream_fail = 1;
          break;
        }

        if (0 != memcmp(hash, blake2s_keyed_kat[i], BLAKE2S_OUTBYTES)) {
          stream_fail = 1;
          break;
        }
      }
    }
    ++total;
    if (stream_fail) {
      printf("fail\n");
      ++failures;
    } else {
      printf("ok\n");
    }
  }

  printf("\n%d/%d tests passed\n", total - failures, total);
  return failures == 0 ? 0 : -1;
}