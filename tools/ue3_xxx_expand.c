/* gears-nx (2026-11-20): expands the compressed streams of an Unreal Engine 3 Xbox 360 package (Gears of War's
 * WarGame/CookedXenon/*.xxx) into one file, for tools/gears_package_shaders.py to scan for shader containers. A host
 * tool, not shipped; the game's data is never committed.
 *
 * Gears' packages (version 374, big-endian) keep their contents in compressed streams, either the whole file after a
 * plain summary or several chunks. A stream: the tag 0x9E2A83C1, the block size (the tag again in this version: UE3's
 * default 0x20000), the compressed and uncompressed totals, one (compressed, uncompressed) size pair per block, then the
 * blocks. A block is LZO1X here (not the LZX of later UE3 Xbox 360 games: Gears 2's are XMemCompress). The streams
 * are found by their tag (not through the summary), and
 * written expanded one after another in file order; the summary and anything not in a stream are left out.
 *
 *   ue3_xxx_expand <package> <out> [index]  (prints: streams, blocks, failed blocks, bytes written)
 * index (gears-nx, 2026-11-27, for tools/gears_shader_records.py): a text file with a line per block, "<stream's offset in
 * the package> <block's offset in the package> <compressed size> <uncompressed size> <its offset in out>", so a place in
 * the expanded file can be traced back to the blocks that hold it (each block decodes on its own).
 * Little-endian streams (gears-nx, 2026-11-27): the packages compressed whole (WarfareGame.xxx, Engine.xxx, the
 * WarfareGame_LOC_*.xxx: 13 files, with the global shaders and the script's materials) store the stream's header and size
 * pairs little-endian (they start with the bytes C1 83 2A 9E); their blocks are the same LZO1X.
 * Build: clang -O2 tools/ue3_xxx_expand.c -o out/tools/ue3_xxx_expand.exe */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define TAG 0x9E2A83C1u

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint32_t le32(const uint8_t *p) { return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0]; }
static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }

/* One block, LZO1X (checked against the blocks' sizes: each decodes to its uncompressed size using exactly its
 * compressed bytes). 0 on success (out holds usize bytes). */
static int expand_block(const uint8_t *src, uint32_t csize, uint8_t *out, uint32_t usize) {
  size_t ip = 0, op = 0;
  unsigned state = 0, t, n;
#define NEED_IN(k) do { if (ip + (k) > csize) return -1; } while (0)
#define LITERALS(k) do { NEED_IN(k); if (op + (k) > usize) return -1; memcpy(out + op, src + ip, (k)); op += (k); ip += (k); } while (0)
#define MATCH(dist, len) do { size_t d_ = (dist), l_ = (len); if (d_ > op || op + l_ > usize) return -1;     for (size_t i_ = 0; i_ < l_; ++i_) out[op + i_] = out[op - d_ + i_]; op += l_; } while (0)
  NEED_IN(1);
  if (src[0] > 17) {
    n = src[0] - 17u;
    ip = 1;
    LITERALS(n);
    state = n >= 4 ? 4 : n;
  }
  for (;;) {
    NEED_IN(1);
    t = src[ip++];
    if (t < 16) {
      if (state == 0) {
        size_t len = t;
        if (t == 0) {
          NEED_IN(1);
          while (src[ip] == 0) { len += 255; ++ip; NEED_IN(1); }
          len += 15u + src[ip++];
        }
        LITERALS(len + 3);
        state = 4;
        continue;
      }
      NEED_IN(1);
      if (state < 4) MATCH(1u + (t >> 2) + ((size_t)src[ip] << 2), 2);
      else MATCH(1u + 0x800u + (t >> 2) + ((size_t)src[ip] << 2), 3);
      ++ip;
      n = t & 3;
    } else if (t >= 64) {
      NEED_IN(1);
      MATCH(1u + ((t >> 2) & 7) + ((size_t)src[ip] << 3), (t >> 5) + 1u);
      ++ip;
      n = t & 3;
    } else if (t >= 32) {
      size_t len = t & 31;
      if (len == 0) {
        NEED_IN(1);
        while (src[ip] == 0) { len += 255; ++ip; NEED_IN(1); }
        len += 31u + src[ip++];
      }
      NEED_IN(2);
      const unsigned v = src[ip] | (unsigned)src[ip + 1] << 8;
      ip += 2;
      MATCH(1u + (v >> 2), len + 2);
      n = v & 3;
    } else {
      size_t dist = (size_t)(t & 8) << 11, len = t & 7;
      if (len == 0) {
        NEED_IN(1);
        while (src[ip] == 0) { len += 255; ++ip; NEED_IN(1); }
        len += 7u + src[ip++];
      }
      NEED_IN(2);
      const unsigned v = src[ip] | (unsigned)src[ip + 1] << 8;
      ip += 2;
      dist += v >> 2;
      if (dist == 0) break;  /* end of stream */
      MATCH(dist + 0x4000u, len + 2);
      n = v & 3;
    }
    state = n;
    LITERALS(n);
  }
#undef NEED_IN
#undef LITERALS
#undef MATCH
  return op == usize ? 0 : -1;
}

int main(int argc, char **argv) {
  if (argc != 3 && argc != 4) {
    fprintf(stderr, "usage: ue3_xxx_expand <package> <out> [index]\n");
    return 2;
  }
  FILE *in = fopen(argv[1], "rb");
  if (!in) {
    fprintf(stderr, "cannot open %s\n", argv[1]);
    return 1;
  }
  fseek(in, 0, SEEK_END);
  const size_t n = (size_t)ftell(in);
  fseek(in, 0, SEEK_SET);
  uint8_t *d = (uint8_t *)malloc(n + 16);
  if (!d || fread(d, 1, n, in) != n) {
    fprintf(stderr, "cannot read %s\n", argv[1]);
    return 1;
  }
  fclose(in);
  FILE *out = fopen(argv[2], "wb");
  if (!out) {
    fprintf(stderr, "cannot write %s\n", argv[2]);
    return 1;
  }
  FILE *index = argc == 4 ? fopen(argv[3], "w") : NULL;
  if (argc == 4 && !index) {
    fprintf(stderr, "cannot write %s\n", argv[3]);
    return 1;
  }
  unsigned streams = 0, blocks = 0, failed = 0;
  size_t written = 0;
  for (size_t o = 0; o + 16 <= n;) {
    uint32_t (*rd)(const uint8_t *) = be32(d + o) == TAG ? be32 : le32(d + o) == TAG ? le32 : NULL;
    if (!rd) {
      ++o;
      continue;
    }
    uint32_t block = rd(d + o + 4);
    if (block == TAG) block = 0x20000;
    const uint32_t total_c = rd(d + o + 8), total_u = rd(d + o + 12);
    /* Not a stream (the summary's tag, whose next word is the version): look on. */
    if (block < 0x1000 || block > 0x100000 || total_u == 0 || total_u > (1u << 30) || total_c > n) {
      ++o;
      continue;
    }
    const uint32_t count = (total_u + block - 1) / block;
    size_t table = o + 16, data = table + (size_t)count * 8;
    if (data > n) {
      ++o;
      continue;
    }
    uint8_t *buffer = (uint8_t *)malloc(block);
    int ok = 1;
    for (uint32_t b = 0; b < count && ok; ++b) {
      const uint32_t csize = rd(d + table + b * 8), usize = rd(d + table + b * 8 + 4);
      if (usize > block || data + csize > n) {
        ok = 0;
        break;
      }
      ++blocks;
      if (expand_block(d + data, csize, buffer, usize) != 0) {
        ++failed;
        memset(buffer, 0, usize);  /* keeps the following blocks at their places */
      }
      fwrite(buffer, 1, usize, out);
      if (index) fprintf(index, "%zu %zu %u %u %zu\n", o, data, csize, usize, written);
      written += usize;
      data += csize;
    }
    free(buffer);
    if (ok) {
      ++streams;
      o = data;
    } else {
      ++o;
    }
  }
  fclose(out);
  if (index) fclose(index);
  printf("streams %u blocks %u failed %u bytes %zu\n", streams, blocks, failed, written);
  free(d);
  return 0;
}
