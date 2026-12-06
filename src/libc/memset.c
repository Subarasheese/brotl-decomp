typedef unsigned int size_t;
void *memset(void *dst0, int c, size_t len0)
{
  char *dst = (char*)dst0;
  size_t len = len0;

  if (len >= 4 && (((unsigned)dst) & 3) == 0)
    {
      unsigned word;
      unsigned *d = (unsigned*)dst;
      c = c & 0xff;
      word = c | (c << 8);
      word |= word << 16;
      while (len >= 16) {
        *d++ = word; *d++ = word; *d++ = word; *d++ = word;
        len -= 16;
      }
      while (len >= 4) { *d++ = word; len -= 4; }
      dst = (char*)d;
    }

  while (len-- > 0)
    *dst++ = c;

  return dst0;
}
