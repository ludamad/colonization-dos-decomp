/* web/zip.js — Minimal client-side ZIP reader (Store + Deflate via Web Streams)
 * and Store-only ZIP writer for building .jsdos bundles in the browser.
 */
(function (global) {
  'use strict';

  function u16le(buf, off) { return buf[off] | (buf[off + 1] << 8); }
  function u32le(buf, off) {
    return (buf[off] | (buf[off + 1] << 8) | (buf[off + 2] << 16) | (buf[off + 3] << 24)) >>> 0;
  }
  function w16le(buf, off, v) { buf[off] = v & 0xFF; buf[off + 1] = (v >>> 8) & 0xFF; }
  function w32le(buf, off, v) {
    buf[off] = v & 0xFF; buf[off + 1] = (v >>> 8) & 0xFF;
    buf[off + 2] = (v >>> 16) & 0xFF; buf[off + 3] = (v >>> 24) & 0xFF;
  }

  async function inflateRaw(compressed) {
    const ds = new DecompressionStream('deflate-raw');
    const writer = ds.writable.getWriter();
    writer.write(compressed);
    writer.close();
    const chunks = [];
    const reader = ds.readable.getReader();
    let total = 0;
    while (true) {
      const { value, done } = await reader.read();
      if (done) break;
      chunks.push(value);
      total += value.length;
    }
    const out = new Uint8Array(total);
    let pos = 0;
    for (const c of chunks) { out.set(c, pos); pos += c.length; }
    return out;
  }

  async function readZip(bytes) {
    // Locate End of Central Directory (PK\x05\x06)
    let eocd = -1;
    for (let i = bytes.length - 22; i >= Math.max(0, bytes.length - 65558); i--) {
      if (bytes[i] === 0x50 && bytes[i + 1] === 0x4B && bytes[i + 2] === 0x05 && bytes[i + 3] === 0x06) {
        eocd = i;
        break;
      }
    }
    if (eocd < 0) throw new Error('Invalid ZIP file');

    const cdCount = u16le(bytes, eocd + 10);
    let pos = u32le(bytes, eocd + 16);
    const dec = new TextDecoder();
    const files = [];

    for (let i = 0; i < cdCount; i++) {
      if (u32le(bytes, pos) !== 0x02014B50) break;
      const method = u16le(bytes, pos + 10);
      const compSize = u32le(bytes, pos + 20);
      const nameLen = u16le(bytes, pos + 28);
      const extraLen = u16le(bytes, pos + 30);
      const cmtLen = u16le(bytes, pos + 32);
      const localOff = u32le(bytes, pos + 42);
      const name = dec.decode(bytes.subarray(pos + 46, pos + 46 + nameLen));
      pos += 46 + nameLen + extraLen + cmtLen;

      if (name.endsWith('/')) continue;
      const lNameLen = u16le(bytes, localOff + 26);
      const lExtraLen = u16le(bytes, localOff + 28);
      const dataStart = localOff + 30 + lNameLen + lExtraLen;
      const raw = bytes.subarray(dataStart, dataStart + compSize);

      let data;
      if (method === 0) data = new Uint8Array(raw);
      else if (method === 8) data = await inflateRaw(raw);
      else continue;

      files.push({ name, data });
    }
    return files;
  }

  function buildZip(entries) {
    const enc = new TextEncoder();
    const crc32 = global.ColonizeBPS.crc32;
    const parts = [];
    const central = [];
    let offset = 0;

    for (const entry of entries) {
      const nameBytes = enc.encode(entry.name);
      const data = entry.data;
      const crc = crc32(data);

      const lh = new Uint8Array(30 + nameBytes.length);
      w32le(lh, 0, 0x04034B50);
      w16le(lh, 4, 20);
      w16le(lh, 8, 0); // Store
      w32le(lh, 14, crc);
      w32le(lh, 18, data.length);
      w32le(lh, 22, data.length);
      w16le(lh, 26, nameBytes.length);
      lh.set(nameBytes, 30);
      parts.push(lh, data);

      const ch = new Uint8Array(46 + nameBytes.length);
      w32le(ch, 0, 0x02014B50);
      w16le(ch, 4, 20);
      w16le(ch, 6, 20);
      w16le(ch, 10, 0);
      w32le(ch, 16, crc);
      w32le(ch, 20, data.length);
      w32le(ch, 24, data.length);
      w16le(ch, 28, nameBytes.length);
      w32le(ch, 42, offset);
      ch.set(nameBytes, 46);
      central.push(ch);

      offset += lh.length + data.length;
    }

    const cdStart = offset;
    let cdSize = 0;
    for (const ch of central) { parts.push(ch); cdSize += ch.length; }

    const eocd = new Uint8Array(22);
    w32le(eocd, 0, 0x06054B50);
    w16le(eocd, 8, entries.length);
    w16le(eocd, 10, entries.length);
    w32le(eocd, 12, cdSize);
    w32le(eocd, 16, cdStart);
    parts.push(eocd);

    const total = cdStart + cdSize + 22;
    const out = new Uint8Array(total);
    let p = 0;
    for (const chunk of parts) { out.set(chunk, p); p += chunk.length; }
    return out;
  }

  global.ColonizeZip = { readZip, buildZip };
})(window);
