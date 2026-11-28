#ifndef VICEROY_TYPES_H
#define VICEROY_TYPES_H

#include <stdint.h>

/* Shared packed 16-bit Borland C89 struct definitions for Sid Meier's
 * Colonization (VICEROY.EXE). Parsed directly by CASM v2 with automatic
 * Borland 16-bit field offset computation and accepted by standard C99. */

struct CrtStream {
  uint8_t *current;
  uint16_t remaining;
  uint8_t *base;
  uint8_t flags;
  uint8_t handle;
};

struct OverlayMemoryCursor {
  uint8_t kind;
  uint8_t owns_block;
  uint32_t block_address;
  uint32_t next_address;
  uint32_t capacity;
  uint32_t remaining;
};

struct Ovl28PackEntry {
  uint8_t kind;
  uint8_t flags;
  uint32_t logical_size;
  uint32_t stored_size;
};

struct Ovl28PackHeader {
  uint16_t open;
  uint16_t reading;
  uint8_t state;
  uint8_t reserved_05;
  uint16_t stream_offset;
  int16_t status;
  uint16_t reserved_0a;
  uint32_t position_word;
  uint32_t end_marker;
  uint32_t logical_size;
  uint16_t entry_index;
  uint8_t prefix[14];
  uint16_t entry_count;
};

struct OverlayFileRecord {
  uint16_t unknown_00;
  uint32_t record_bytes;
  uint32_t file_offset;
};

struct OverlayResourceFile {
  uint16_t handle;
  uint8_t reserved_02[4];
  uint16_t stream;
  uint8_t reserved_08[16];
  uint16_t record_index;
  uint8_t reserved_1a[18];
  uint32_t payload_bytes;
  uint8_t reserved_30[154];
};

struct OverlayResourceHeader {
  uint8_t mode;
  uint8_t reserved_01;
  uint16_t class_flag;
  int16_t category;
  uint16_t table[16];
  uint16_t entry_count;
  uint8_t reserved_28[104];
  uint16_t word_90;
  uint16_t word_92;
  uint32_t data_bytes;
};

struct OverlayResourceInputEntry {
  uint8_t reserved_00[4];
  uint16_t data_bytes;
  uint16_t reserved_06;
  uint16_t word_08;
  uint16_t word_0a;
  uint16_t word_0c;
  uint16_t word_0e;
};

struct OverlayResourceEntry {
  uint32_t data_address;
  uint16_t word_04;
  uint16_t word_06;
  uint16_t word_08;
  uint16_t word_0a;
};

struct OverlayResourceBlock {
  uint16_t simple_class;
  uint16_t category;
  uint16_t entry_count;
  uint16_t reserved_06;
  uint16_t table[16];
  uint16_t word_28;
  uint16_t word_2a;
  uint8_t mode;
  uint8_t reserved_2d;
  uint16_t scratch_words[10];
};

struct OverlayTableHeader {
  uint16_t record_bytes;
  uint16_t record_count;
  uint8_t reserved_04[4];
};

#endif
