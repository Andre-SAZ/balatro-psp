#!/usr/bin/env node
import fs from 'fs';
import path from 'path';
import zlib from 'zlib';

const RAW_DIR = '/home/andre-ste/balatro-psp/assets_raw/textures/1x';
const RAW_FONT = '/home/andre-ste/balatro-psp/assets_raw/fonts/m6x11plus.ttf';
const OUT_TEX_DIR = '/home/andre-ste/balatro-psp/assets/textures';
const OUT_FONT_DIR = '/home/andre-ste/balatro-psp/assets/fonts';

fs.mkdirSync(OUT_TEX_DIR, { recursive: true });
fs.mkdirSync(OUT_FONT_DIR, { recursive: true });

// --- Minimal PNG RGBA8 decoder/encoder (colorType=6, bitDepth=8, interlace=0) ---

const CRC_TABLE = new Uint32Array(256);
for (let n = 0; n < 256; n++) {
  let c = n;
  for (let k = 0; k < 8; k++) {
    c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
  }
  CRC_TABLE[n] = c >>> 0;
}

function crc32(buf) {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) {
    c = CRC_TABLE[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  }
  return (c ^ 0xffffffff) >>> 0;
}

function paethPredictor(a, b, c) {
  const p = a + b - c;
  const pa = Math.abs(p - a);
  const pb = Math.abs(p - b);
  const pc = Math.abs(p - c);
  if (pa <= pb && pa <= pc) return a;
  if (pb <= pc) return b;
  return c;
}

function decodePNG(filePath) {
  const buf = fs.readFileSync(filePath);
  const sig = buf.subarray(0, 8);
  if (!sig.equals(Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]))) {
    throw new Error(`Invalid PNG signature: ${filePath}`);
  }

  let width = 0;
  let height = 0;
  const idatChunks = [];
  let offset = 8;

  while (offset < buf.length) {
    const length = buf.readUInt32BE(offset);
    const type = buf.subarray(offset + 4, offset + 8).toString('ascii');
    const data = buf.subarray(offset + 8, offset + 8 + length);
    offset += 12 + length;

    if (type === 'IHDR') {
      width = data.readUInt32BE(0);
      height = data.readUInt32BE(4);
      const bitDepth = data[8];
      const colorType = data[9];
      const interlace = data[12];
      if (bitDepth !== 8 || colorType !== 6 || interlace !== 0) {
        throw new Error(`Unsupported PNG format in ${filePath}: depth=${bitDepth}, type=${colorType}, interlace=${interlace}`);
      }
    } else if (type === 'IDAT') {
      idatChunks.push(data);
    } else if (type === 'IEND') {
      break;
    }
  }

  const raw = zlib.inflateSync(Buffer.concat(idatChunks));
  const bpp = 4;
  const stride = width * bpp;
  const pixels = new Uint8Array(width * height * bpp);

  for (let y = 0; y < height; y++) {
    const filter = raw[y * (stride + 1)];
    const srcRow = y * (stride + 1) + 1;
    const dstRow = y * stride;

    for (let x = 0; x < stride; x++) {
      const val = raw[srcRow + x];
      const a = x >= bpp ? pixels[dstRow + x - bpp] : 0;
      const b = y > 0 ? pixels[dstRow - stride + x] : 0;
      const c = (x >= bpp && y > 0) ? pixels[dstRow - stride + x - bpp] : 0;

      let recon = val;
      if (filter === 1) recon = (val + a) & 0xff;
      else if (filter === 2) recon = (val + b) & 0xff;
      else if (filter === 3) recon = (val + ((a + b) >> 1)) & 0xff;
      else if (filter === 4) recon = (val + paethPredictor(a, b, c)) & 0xff;
      else if (filter !== 0) throw new Error(`Unknown PNG filter ${filter}`);

      pixels[dstRow + x] = recon;
    }
  }

  return { width, height, pixels };
}

function makeChunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length, 0);
  const typeBuf = Buffer.from(type, 'ascii');
  const crcBuf = Buffer.alloc(4);
  crcBuf.writeUInt32BE(crc32(Buffer.concat([typeBuf, data])), 0);
  return Buffer.concat([len, typeBuf, data, crcBuf]);
}

function encodePNG(img, outPath) {
  const { width, height, pixels } = img;
  const stride = width * 4;
  const raw = Buffer.alloc((stride + 1) * height);

  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0; // Filter: None
    raw.set(pixels.subarray(y * stride, (y + 1) * stride), y * (stride + 1) + 1);
  }

  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8; // bitDepth
  ihdr[9] = 6; // RGBA
  ihdr[10] = 0;
  ihdr[11] = 0;
  ihdr[12] = 0;

  const compressed = zlib.deflateSync(raw, { level: 9 });
  const png = Buffer.concat([
    Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]),
    makeChunk('IHDR', ihdr),
    makeChunk('IDAT', compressed),
    makeChunk('IEND', Buffer.alloc(0)),
  ]);
  fs.writeFileSync(outPath, png);
}

// --- High-quality premultiplied box/area downsampler for clean per-cell resizing ---

function resizeRegionInto(src, sx, sy, sw, sh, dst, dx, dy, dw, dh) {
  const scaleX = sw / dw;
  const scaleY = sh / dh;

  for (let y = 0; y < dh; y++) {
    const srcY0 = sy + y * scaleY;
    const srcY1 = sy + (y + 1) * scaleY;
    const iy0 = Math.floor(srcY0);
    const iy1 = Math.min(sy + sh - 1, Math.floor(srcY1));

    for (let x = 0; x < dw; x++) {
      const srcX0 = sx + x * scaleX;
      const srcX1 = sx + (x + 1) * scaleX;
      const ix0 = Math.floor(srcX0);
      const ix1 = Math.min(sx + sw - 1, Math.floor(srcX1));

      let r = 0, g = 0, b = 0, a = 0, totalW = 0;

      for (let py = iy0; py <= iy1; py++) {
        const wy = Math.min(py + 1, srcY1) - Math.max(py, srcY0);
        if (wy <= 0) continue;

        for (let px = ix0; px <= ix1; px++) {
          const wx = Math.min(px + 1, srcX1) - Math.max(px, srcX0);
          if (wx <= 0) continue;

          const w = wx * wy;
          const idx = (py * src.width + px) * 4;
          const sa = src.pixels[idx + 3] / 255;

          r += src.pixels[idx] * sa * w;
          g += src.pixels[idx + 1] * sa * w;
          b += src.pixels[idx + 2] * sa * w;
          a += sa * w;
          totalW += w;
        }
      }

      const outIdx = ((dy + y) * dst.width + (dx + x)) * 4;
      if (totalW > 0 && a > 1e-6) {
        dst.pixels[outIdx] = Math.min(255, Math.round(r / a));
        dst.pixels[outIdx + 1] = Math.min(255, Math.round(g / a));
        dst.pixels[outIdx + 2] = Math.min(255, Math.round(b / a));
        dst.pixels[outIdx + 3] = Math.min(255, Math.round((a / totalW) * 255));
      } else {
        dst.pixels[outIdx] = 0;
        dst.pixels[outIdx + 1] = 0;
        dst.pixels[outIdx + 2] = 0;
        dst.pixels[outIdx + 3] = 0;
      }
    }
  }
}

function resizeGrid(srcFile, outFile, cols, rows, srcCellW, srcCellH, dstCellW, dstCellH, startRow = 0, numRows = rows) {
  const src = decodePNG(path.join(RAW_DIR, srcFile));
  const dst = {
    width: cols * dstCellW,
    height: numRows * dstCellH,
    pixels: new Uint8Array(cols * dstCellW * numRows * dstCellH * 4),
  };

  for (let r = 0; r < numRows; r++) {
    for (let c = 0; c < cols; c++) {
      resizeRegionInto(
        src,
        c * srcCellW,
        (startRow + r) * srcCellH,
        srcCellW,
        srcCellH,
        dst,
        c * dstCellW,
        r * dstCellH,
        dstCellW,
        dstCellH
      );
    }
  }

  encodePNG(dst, path.join(OUT_TEX_DIR, outFile));
  return dst;
}

function resizeWhole(srcFile, outFile, dstW, dstH) {
  const src = decodePNG(path.join(RAW_DIR, srcFile));
  const dst = {
    width: dstW,
    height: dstH,
    pixels: new Uint8Array(dstW * dstH * 4),
  };
  resizeRegionInto(src, 0, 0, src.width, src.height, dst, 0, 0, dstW, dstH);
  encodePNG(dst, path.join(OUT_TEX_DIR, outFile));
  return dst;
}

function buildBlindChips() {
  const src = decodePNG(path.join(RAW_DIR, 'BlindChips.png'));
  // 31 blind rows, take frame 0 (col 0, 34x34 each), pack into 8x4 grid of 24x24
  const dstCols = 8;
  const dstRows = 4;
  const cell = 24;
  const dst = {
    width: dstCols * cell,
    height: dstRows * cell,
    pixels: new Uint8Array(dstCols * cell * dstRows * cell * 4),
  };
  const totalBlinds = Math.floor(src.height / 34);
  for (let i = 0; i < totalBlinds && i < dstCols * dstRows; i++) {
    const dc = i % dstCols;
    const dr = Math.floor(i / dstCols);
    resizeRegionInto(src, 0, i * 34, 34, 34, dst, dc * cell, dr * cell, cell, cell);
  }
  encodePNG(dst, path.join(OUT_TEX_DIR, 'blind_chips.png'));
  return dst;
}

// --- Execute Asset Pipeline ---

const CARD_W = 36;
const CARD_H = 48;

const outputs = [
  ['deck.png',        resizeGrid('8BitDeck.png',          'deck.png',        13, 4, 71, 95, CARD_W, CARD_H)],
  ['enhancers.png',   resizeGrid('Enhancers.png',         'enhancers.png',    7, 5, 71, 95, CARD_W, CARD_H)],
  ['jokers_0.png',    resizeGrid('Jokers.png',            'jokers_0.png',    10, 16, 71, 95, CARD_W, CARD_H, 0, 8)],
  ['jokers_1.png',    resizeGrid('Jokers.png',            'jokers_1.png',    10, 16, 71, 95, CARD_W, CARD_H, 8, 8)],
  ['tarots.png',      resizeGrid('Tarots.png',            'tarots.png',      10, 6, 71, 95, CARD_W, CARD_H)],
  ['vouchers.png',    resizeGrid('Vouchers.png',          'vouchers.png',     9, 4, 71, 95, CARD_W, CARD_H)],
  ['boosters.png',    resizeGrid('boosters.png',          'boosters.png',     4, 9, 71, 95, CARD_W, CARD_H)],
  ['stickers.png',    resizeGrid('stickers.png',          'stickers.png',     5, 3, 71, 95, CARD_W, CARD_H)],
  ['blind_chips.png', buildBlindChips()],
  ['chips.png',       resizeGrid('chips.png',             'chips.png',        5, 2, 29, 29, 20, 20)],
  ['tags.png',        resizeGrid('tags.png',              'tags.png',         6, 5, 34, 34, 24, 24)],
  ['shop_sign.png',   resizeGrid('ShopSignAnimation.png', 'shop_sign.png',    4, 1, 113, 57, 64, 32)],
  ['logo.png',        resizeWhole('balatro.png',          'logo.png',        168, 109)],
];

// Copy tiny ui_assets.png as-is (72x36)
fs.copyFileSync(path.join(RAW_DIR, 'ui_assets.png'), path.join(OUT_TEX_DIR, 'ui_assets.png'));
const uiImg = decodePNG(path.join(OUT_TEX_DIR, 'ui_assets.png'));
outputs.push(['ui_assets.png', uiImg]);

// Copy main pixel font
fs.copyFileSync(RAW_FONT, path.join(OUT_FONT_DIR, 'm6x11plus.ttf'));

// Print VRAM / size report
let totalRGBA32 = 0;
let totalDisk = 0;
console.log('Generated PSP assets (all <= 512x512):');
for (const [name, img] of outputs) {
  const diskBytes = fs.statSync(path.join(OUT_TEX_DIR, name)).size;
  const mem32 = img.width * img.height * 4;
  totalRGBA32 += mem32;
  totalDisk += diskBytes;
  const ok = img.width <= 512 && img.height <= 512 ? 'OK' : 'TOO BIG!';
  console.log(
    `  ${name.padEnd(18)} ${String(img.width).padStart(3)}x${String(img.height).padEnd(3)} [${ok}]  ` +
    `PNG: ${(diskBytes / 1024).toFixed(1).padStart(6)} KB  RGBA32: ${(mem32 / 1024).toFixed(1).padStart(6)} KB`
  );
}
console.log(`Total PNG disk: ${(totalDisk / 1024).toFixed(1)} KB | Total RGBA32 (if all loaded simultaneously): ${(totalRGBA32 / 1024 / 1024).toFixed(2)} MB`);
console.log(`Font copied: ${path.join(OUT_FONT_DIR, 'm6x11plus.ttf')}`);
