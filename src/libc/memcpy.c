typedef unsigned int size_t;
void *memcpy(void *dst0, const void *src0, size_t len0)
{
  char *dst = (char*)dst0;
  const char *src = (const char*)src0;
  size_t len = len0;

  if (len >= 16 && (((unsigned)src | (unsigned)dst) & 3) == 0)
    {
      unsigned *d = (unsigned*)dst;
      const unsigned *s = (const unsigned*)src;
      do {
        *d++ = *s++; *d++ = *s++; *d++ = *s++; *d++ = *s++;
        len -= 16;
      } while (len >= 16);
      while (len >= 4) { *d++ = *s++; len -= 4; }
      dst = (char*)d;
      src = (const char*)s;
    }

  while (len-- != 0)
    *dst++ = *src++;

  return dst0;
}
