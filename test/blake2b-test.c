#include "../include/blake2.h"
#include "blake2-kat.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  uint8_t key[BLAKE2B_KEYBYTES];
  uint8_t buf[BLAKE2_KAT_LENGTH];
  size_t i, step;
  int failures = 0;
  int total = 0;

  for (i = 0; i < BLAKE2B_KEYBYTES; ++i)
    key[i] = (uint8_t)i;

  for (i = 0; i < BLAKE2_KAT_LENGTH; ++i)
    buf[i] = (uint8_t)i;

  /* Test simple API */
  printf("BLAKE2b simple API ... ");
  fflush(stdout);
  {
    int simple_fail = 0;
    for (i = 0; i < BLAKE2_KAT_LENGTH; ++i) {
      uint8_t hash[BLAKE2B_OUTBYTES];
      blake2b(hash, BLAKE2B_OUTBYTES, buf, i, key, BLAKE2B_KEYBYTES);

      if (0 != memcmp(hash, blake2b_keyed_kat[i], BLAKE2B_OUTBYTES)) {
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
  printf("BLAKE2b streaming API ... ");
  fflush(stdout);
  {
    int stream_fail = 0;
    for (step = 1; step < BLAKE2B_BLOCKBYTES && !stream_fail; ++step) {
      for (i = 0; i < BLAKE2_KAT_LENGTH; ++i) {
        uint8_t hash[BLAKE2B_OUTBYTES];
        blake2b_state S;
        uint8_t *p = buf;
        size_t mlen = i;
        int err = 0;

        if ((err = blake2b_init_key(&S, BLAKE2B_OUTBYTES, key, BLAKE2B_KEYBYTES)) < 0) {
          stream_fail = 1;
          break;
        }

        while (mlen >= step) {
          if ((err = blake2b_update(&S, p, step)) < 0) {
            stream_fail = 1;
            break;
          }
          mlen -= step;
          p += step;
        }
        if (stream_fail)
          break;

        if ((err = blake2b_update(&S, p, mlen)) < 0) {
          stream_fail = 1;
          break;
        }
        if ((err = blake2b_final(&S, hash, BLAKE2B_OUTBYTES)) < 0) {
          stream_fail = 1;
          break;
        }

        if (0 != memcmp(hash, blake2b_keyed_kat[i], BLAKE2B_OUTBYTES)) {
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