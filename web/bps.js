/* web/bps.js — Pure client-side BPS v1 binary patcher (zero dependencies).
 * Applies our zero-copyright .bps patches directly in the browser to a user's
 * uploaded original 1994 VICEROY.EXE.
 */
(function (global) {
  'use strict';

  const CRC_TABLE = new Uint32Array(256);
  for (let i = 0; i < 256; i++) {
    let c = i;
    for (let k = 0; k < 8; k++) {
      c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) : (c >>> 1);
    }
    CRC_TABLE[i] = c >>> 0;
  }

  function crc32(bytes, end) {
    let crc = 0xFFFFFFFF;
    const len = end === undefined ? bytes.length : end;
    for (let i = 0; i < len; i++) {
      crc = CRC_TABLE[(crc ^ bytes[i]) & 0xFF] ^ (crc >>> 8);
    }
    return (crc ^ 0xFFFFFFFF) >>> 0;
  }

  function u32le(buf, off) {
    return (buf[off] | (buf[off + 1] << 8) | (buf[off + 2] << 16) | (buf[off + 3] << 24)) >>> 0;
  }

  function applyBPS(source, patch) {
    if (patch.length < 16 ||
        patch[0] !== 0x42 || patch[1] !== 0x50 || patch[2] !== 0x53 || patch[3] !== 0x31) {
      throw new Error('Invalid BPS1 header');
    }
    const footerOff = patch.length - 12;
    const expectedSrcCrc = u32le(patch, footerOff);
    const expectedDstCrc = u32le(patch, footerOff + 4);
    const expectedPatchCrc = u32le(patch, footerOff + 8);

    const actualPatchCrc = crc32(patch, footerOff + 8);
    if (actualPatchCrc !== expectedPatchCrc) {
      throw new Error('BPS patch file checksum mismatch');
    }
    const actualSrcCrc = crc32(source);
    if (actualSrcCrc !== expectedSrcCrc) {
      throw new Error(
        'Uploaded VICEROY.EXE CRC32 mismatch (got 0x' + actualSrcCrc.toString(16) +
        ', expected 0x' + expectedSrcCrc.toString(16) + '). Please upload stock 1994 VICEROY.EXE (494,910 bytes).'
      );
    }

    let pos = 4;
    function readVLV() {
      let data = 0, shift = 1;
      while (true) {
        const x = patch[pos++];
        data += (x & 0x7F) * shift;
        if (x & 0x80) break;
        shift <<= 7;
        data += shift;
      }
      return data;
    }

    const srcSize = readVLV();
    const dstSize = readVLV();
    const metaSize = readVLV();
    pos += metaSize;

    if (source.length !== srcSize) {
      throw new Error('Source size mismatch: got ' + source.length + ', expected ' + srcSize);
    }

    const target = new Uint8Array(dstSize);
    let outPos = 0;
    let srcRel = 0;
    let dstRel = 0;

    while (pos < footerOff) {
      const data = readVLV();
      const cmd = data & 3;
      const len = (data >>> 2) + 1;
      if (cmd === 0) {
        // SourceRead
        for (let i = 0; i < len; i++) {
          target[outPos] = source[outPos];
          outPos++;
        }
      } else if (cmd === 1) {
        // TargetRead
        for (let i = 0; i < len; i++) {
          target[outPos++] = patch[pos++];
        }
      } else if (cmd === 2) {
        // SourceCopy
        const d = readVLV();
        srcRel += (d & 1) ? -(d >>> 1) : (d >>> 1);
        for (let i = 0; i < len; i++) {
          target[outPos++] = source[srcRel++];
        }
      } else {
        // TargetCopy
        const d = readVLV();
        dstRel += (d & 1) ? -(d >>> 1) : (d >>> 1);
        for (let i = 0; i < len; i++) {
          target[outPos++] = target[dstRel++];
        }
      }
    }

    const actualDstCrc = crc32(target);
    if (actualDstCrc !== expectedDstCrc) {
      throw new Error('Patched output CRC32 mismatch');
    }
    return target;
  }

  global.ColonizeBPS = { applyBPS, crc32 };
})(window);
