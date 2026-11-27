#!/usr/bin/env node
import fs from 'fs';
import path from 'path';
import zlib from 'zlib';

const RAW_DIR = '/home/andre-ste/balatro-psp/assets_raw/textures/1x';
const RAW_FONT = '/home/andre-ste/balatro-psp/assets_raw/fonts/m6x11plus.ttf';
const OUT_TEX_DIR = '/home/andre-ste/balatro-psp/assets/textures';
const OUT_FONT_DIR = '/home/andre-ste/balatro-psp/assets/fonts';
const OUT_XMB_DIR = '/home/andre-ste/balatro-psp/assets/xmb';

fs.mkdirSync(OUT_TEX_DIR, { recursive: true });
fs.mkdirSync(OUT_FONT_DIR, { recursive: true });
fs.mkdirSync(OUT_XMB_DIR, { recursive: true });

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

function alphaBlit(src, dst, dx, dy) {
  for (let y = 0; y < src.height; y++) {
    const ty = dy + y;
    if (ty < 0 || ty >= dst.height) continue;
    for (let x = 0; x < src.width; x++) {
      const tx = dx + x;
      if (tx < 0 || tx >= dst.width) continue;
      const si = (y * src.width + x) * 4;
      const sa = src.pixels[si + 3] / 255;
      if (sa <= 0) continue;
      const di = (ty * dst.width + tx) * 4;
      const inv = 1 - sa;
      dst.pixels[di]     = Math.min(255, Math.round(src.pixels[si] * sa + dst.pixels[di] * inv));
      dst.pixels[di + 1] = Math.min(255, Math.round(src.pixels[si + 1] * sa + dst.pixels[di + 1] * inv));
      dst.pixels[di + 2] = Math.min(255, Math.round(src.pixels[si + 2] * sa + dst.pixels[di + 2] * inv));
      dst.pixels[di + 3] = 255;
    }
  }
}

function fillBalatroSwirl(w, h) {
  const img = { width: w, height: h, pixels: new Uint8Array(w * h * 4) };
  const cx = w * 0.5;
  const cy = h * 0.5;
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const nx = (x - cx) / Math.max(1, cx);
      const ny = (y - cy) / Math.max(1, cy);
      const dist = Math.sqrt(nx * nx + ny * ny);
      const angle = Math.atan2(ny, nx) + dist * 2.4;
      const wave = 0.5 + 0.5 * Math.sin(angle * 3.0 + dist * 4.5);
      const vig = Math.max(0.45, 1.0 - dist * 0.35);
      // Crimson (#9c1e2a) to Navy (#1d3a6e) swirl
      const r = Math.round((32 + wave * 140) * vig);
      const g = Math.round((56 - wave * 20) * vig);
      const b = Math.round((112 - wave * 64) * vig);
      const idx = (y * w + x) * 4;
      img.pixels[idx] = r;
      img.pixels[idx + 1] = g;
      img.pixels[idx + 2] = b;
      img.pixels[idx + 3] = 255;
    }
  }
  return img;
}

function decodeBaselineJPEG(filePath) {
  const buf = fs.readFileSync(filePath);
  if (buf[0] !== 0xff || buf[1] !== 0xd8) throw new Error(`Invalid JPEG: ${filePath}`);
  const zigzag = [
     0,  1,  5,  6, 14, 15, 27, 28,
     2,  4,  7, 13, 16, 26, 29, 42,
     3,  8, 12, 17, 25, 30, 41, 43,
     9, 11, 18, 24, 31, 40, 44, 53,
    10, 19, 23, 32, 39, 45, 52, 54,
    20, 22, 33, 38, 46, 51, 55, 60,
    21, 34, 37, 47, 50, 56, 59, 61,
    35, 36, 48, 49, 57, 58, 62, 63,
  ];
  const unzig = new Int32Array(64);
  for (let i = 0; i < 64; i++) unzig[zigzag[i]] = i;

  const qtables = new Array(4);
  const huffDC = new Array(4);
  const huffAC = new Array(4);
  let width = 0, height = 0, restartInterval = 0;
  const comps = [];
  let scanOffset = 0;

  let pos = 2;
  while (pos < buf.length) {
    if (buf[pos] !== 0xff) break;
    while (buf[pos] === 0xff) pos++;
    const marker = buf[pos++];
    if (marker === 0xd9) break;
    const len = buf.readUInt16BE(pos);
    const end = pos + len;
    pos += 2;

    if (marker === 0xdb) {
      while (pos < end) {
        const pq = buf[pos] >> 4, tq = buf[pos] & 0x0f;
        pos++;
        const qt = new Int32Array(64);
        for (let i = 0; i < 64; i++) {
          qt[i] = pq ? buf.readUInt16BE(pos + i * 2) : buf[pos + i];
        }
        pos += pq ? 128 : 64;
        qtables[tq] = qt;
      }
    } else if (marker === 0xc0) {
      pos++; // precision
      height = buf.readUInt16BE(pos); pos += 2;
      width = buf.readUInt16BE(pos); pos += 2;
      const nc = buf[pos++];
      for (let c = 0; c < nc; c++) {
        const id = buf[pos++];
        const samp = buf[pos++];
        const tq = buf[pos++];
        comps.push({ id, h: samp >> 4, v: samp & 0x0f, tq, dcId: 0, acId: 0, pred: 0 });
      }
    } else if (marker === 0xc4) {
      while (pos < end) {
        const tc = buf[pos] >> 4, th = buf[pos] & 0x0f;
        pos++;
        const counts = buf.subarray(pos, pos + 16);
        pos += 16;
        const table = [];
        let code = 0;
        for (let bits = 1; bits <= 16; bits++) {
          for (let j = 0; j < counts[bits - 1]; j++) {
            table.push({ bits, code, sym: buf[pos++] });
            code++;
          }
          code <<= 1;
        }
        // Build fast lookup by length
        const byLen = Array.from({ length: 17 }, () => new Map());
        for (const e of table) byLen[e.bits].set(e.code, e.sym);
        if (tc === 0) huffDC[th] = byLen;
        else huffAC[th] = byLen;
      }
    } else if (marker === 0xdd) {
      restartInterval = buf.readUInt16BE(pos);
    } else if (marker === 0xda) {
      const ns = buf[pos++];
      for (let i = 0; i < ns; i++) {
        const cid = buf[pos++];
        const tdta = buf[pos++];
        const comp = comps.find(c => c.id === cid);
        if (comp) { comp.dcId = tdta >> 4; comp.acId = tdta & 0x0f; }
      }
      scanOffset = end;
      break;
    }
    pos = end;
  }

  // Bit reader over entropy-coded segment
  let bpos = scanOffset, bitBuf = 0, bitCnt = 0;
  function nextBit() {
    if (bitCnt === 0) {
      let b = buf[bpos++];
      if (b === 0xff) {
        const next = buf[bpos++];
        if (next !== 0x00) { bpos -= 2; return 0; }
      }
      bitBuf = b;
      bitCnt = 8;
    }
    bitCnt--;
    return (bitBuf >> bitCnt) & 1;
  }
  function readBits(n) {
    let v = 0;
    for (let i = 0; i < n; i++) v = (v << 1) | nextBit();
    return v;
  }
  function extend(v, n) {
    return v < (1 << (n - 1)) ? v - ((1 << n) - 1) : v;
  }
  function decodeHuff(byLen) {
    let code = 0;
    for (let bits = 1; bits <= 16; bits++) {
      code = (code << 1) | nextBit();
      const sym = byLen[bits].get(code);
      if (sym !== undefined) return sym;
    }
    return 0;
  }

  // Precompute cosine table for 8x8 IDCT
  const cosT = new Float64Array(64);
  for (let u = 0; u < 8; u++) {
    const cu = u === 0 ? 1 / Math.SQRT2 : 1;
    for (let x = 0; x < 8; x++) {
      cosT[u * 8 + x] = cu * Math.cos(((2 * x + 1) * u * Math.PI) / 16) * 0.5;
    }
  }
  function idct8x8(coeff) {
    const tmp = new Float64Array(64);
    for (let y = 0; y < 8; y++) {
      for (let x = 0; x < 8; x++) {
        let s = 0;
        for (let u = 0; u < 8; u++) s += coeff[y * 8 + u] * cosT[u * 8 + x];
        tmp[y * 8 + x] = s;
      }
    }
    const out = new Float64Array(64);
    for (let x = 0; x < 8; x++) {
      for (let y = 0; y < 8; y++) {
        let s = 0;
        for (let v = 0; v < 8; v++) s += tmp[v * 8 + x] * cosT[v * 8 + y];
        out[y * 8 + x] = s + 128;
      }
    }
    return out;
  }

  const maxH = Math.max(...comps.map(c => c.h));
  const maxV = Math.max(...comps.map(c => c.v));
  const mcuW = maxH * 8, mcuH = maxV * 8;
  const mcusX = Math.ceil(width / mcuW), mcusY = Math.ceil(height / mcuH);
  const pixels = new Uint8Array(width * height * 4);

  const blockCoeff = new Float64Array(64);
  let mcuCount = 0;
  for (let my = 0; my < mcusY; my++) {
    for (let mx = 0; mx < mcusX; mx++) {
      if (restartInterval > 0 && mcuCount > 0 && mcuCount % restartInterval === 0) {
        bitCnt = 0;
        if (buf[bpos] === 0xff && buf[bpos + 1] >= 0xd0 && buf[bpos + 1] <= 0xd7) bpos += 2;
        for (const c of comps) c.pred = 0;
      }
      mcuCount++;

      const compBlocks = comps.map(c => {
        const blocks = [];
        const qt = qtables[c.tq];
        for (let bv = 0; bv < c.v; bv++) {
          for (let bh = 0; bh < c.h; bh++) {
            blockCoeff.fill(0);
            const t = decodeHuff(huffDC[c.dcId]);
            const diff = t ? extend(readBits(t), t) : 0;
            c.pred += diff;
            blockCoeff[0] = c.pred * qt[0];
            for (let k = 1; k < 64; ) {
              const rs = decodeHuff(huffAC[c.acId]);
              if (rs === 0x00) break;
              const r = rs >> 4, s = rs & 0x0f;
              k += r;
              if (k >= 64) break;
              if (s) blockCoeff[unzig[k]] = extend(readBits(s), s) * qt[k];
              k++;
            }
            blocks.push(idct8x8(blockCoeff));
          }
        }
        return blocks;
      });

      for (let py = 0; py < mcuH; py++) {
        const gy = my * mcuH + py;
        if (gy >= height) continue;
        for (let px = 0; px < mcuW; px++) {
          const gx = mx * mcuW + px;
          if (gx >= width) continue;
          const sample = (ci) => {
            const c = comps[ci];
            const sx = Math.floor((px * c.h) / maxH);
            const sy = Math.floor((py * c.v) / maxV);
            const bx = sx >> 3, by = sy >> 3;
            return compBlocks[ci][by * c.h + bx][(sy & 7) * 8 + (sx & 7)];
          };
          const Y = sample(0);
          const Cb = sample(1) - 128;
          const Cr = sample(2) - 128;
          const idx = (gy * width + gx) * 4;
          pixels[idx]     = Math.max(0, Math.min(255, Math.round(Y + 1.402 * Cr)));
          pixels[idx + 1] = Math.max(0, Math.min(255, Math.round(Y - 0.344136 * Cb - 0.714136 * Cr)));
          pixels[idx + 2] = Math.max(0, Math.min(255, Math.round(Y + 1.772 * Cb)));
          pixels[idx + 3] = 255;
        }
      }
    }
  }
  return { width, height, pixels };
}

function resizeCoverInto(src, dstW, dstH) {
  const dst = { width: dstW, height: dstH, pixels: new Uint8Array(dstW * dstH * 4) };
  const srcRatio = src.width / src.height;
  const dstRatio = dstW / dstH;
  let sx = 0, sy = 0, sw = src.width, sh = src.height;
  if (srcRatio > dstRatio) {
    sw = src.height * dstRatio;
    sx = (src.width - sw) * 0.5;
  } else {
    sh = src.width / dstRatio;
    sy = (src.height - sh) * 0.5;
  }
  resizeRegionInto(src, sx, sy, sw, sh, dst, 0, 0, dstW, dstH);
  return dst;
}

function buildXmbAssets() {
  const coverPath = '/home/andre-ste/balatro-psp/assets_raw/cover.jpg';
  if (fs.existsSync(coverPath)) {
    const cover = decodeBaselineJPEG(coverPath);
    encodePNG(resizeCoverInto(cover, 144, 80), path.join(OUT_XMB_DIR, 'ICON0.PNG'));
    encodePNG(resizeCoverInto(cover, 480, 272), path.join(OUT_XMB_DIR, 'PIC1.PNG'));
    console.log(`XMB assets generated from cover.jpg: ICON0.PNG (144x80), PIC1.PNG (480x272)`);
    return;
  }

  const rawLogo = decodePNG(path.join(RAW_DIR, 'balatro.png'));

  // ICON0.PNG: 144x80 official PSP XMB icon
  const icon = fillBalatroSwirl(144, 80);
  const iconLogoW = 112;
  const iconLogoH = 72;
  const iconLogo = { width: iconLogoW, height: iconLogoH, pixels: new Uint8Array(iconLogoW * iconLogoH * 4) };
  resizeRegionInto(rawLogo, 0, 0, rawLogo.width, rawLogo.height, iconLogo, 0, 0, iconLogoW, iconLogoH);
  alphaBlit(iconLogo, icon, Math.floor((144 - iconLogoW) / 2), Math.floor((80 - iconLogoH) / 2));
  encodePNG(icon, path.join(OUT_XMB_DIR, 'ICON0.PNG'));

  // PIC1.PNG: 480x272 official PSP XMB background
  const pic1 = fillBalatroSwirl(480, 272);
  const bgLogoW = 216;
  const bgLogoH = 140;
  const bgLogo = { width: bgLogoW, height: bgLogoH, pixels: new Uint8Array(bgLogoW * bgLogoH * 4) };
  resizeRegionInto(rawLogo, 0, 0, rawLogo.width, rawLogo.height, bgLogo, 0, 0, bgLogoW, bgLogoH);
  alphaBlit(bgLogo, pic1, Math.floor((480 - bgLogoW) / 2), 46);
  encodePNG(pic1, path.join(OUT_XMB_DIR, 'PIC1.PNG'));

  console.log(`XMB assets generated: ${path.join(OUT_XMB_DIR, 'ICON0.PNG')} (144x80), ${path.join(OUT_XMB_DIR, 'PIC1.PNG')} (480x272)`);
}

function buildButtonSprites() {
  const srcPath = '/home/andre-ste/balatro-psp/assets_raw/buttons_raw.png';
  if (!fs.existsSync(srcPath)) return;
  const src = decodePNG(srcPath);
  // 10 icons (18x18 each): Cross, Circle, Square, Triangle, Up, Down, Left, Right, L1, R1
  const picks = [
    [0, 0], [1, 0], [2, 0], [3, 0],
    [4, 0], [5, 0], [6, 0], [7, 0],
    [2, 1], [3, 1],
  ];
  const cell = 18;
  const dst = { width: picks.length * cell, height: cell, pixels: new Uint8Array(picks.length * cell * cell * 4) };
  for (let i = 0; i < picks.length; i++) {
    const [col, row] = picks[i];
    const sx0 = 1 + col * 19;
    const sy0 = (row === 0) ? 14 : 33;
    for (let y = 0; y < cell; y++) {
      for (let x = 0; x < cell; x++) {
        const si = ((sy0 + y) * src.width + (sx0 + x)) * 4;
        const r = src.pixels[si], g = src.pixels[si + 1], b = src.pixels[si + 2], a = src.pixels[si + 3];
        // Key out lavender cell bg (195,134,255) and grid line purple (138,90,157)
        const isLav = Math.abs(r - 195) <= 6 && Math.abs(g - 134) <= 6 && Math.abs(b - 255) <= 6;
        const isGrid = Math.abs(r - 138) <= 6 && Math.abs(g - 90) <= 6 && Math.abs(b - 157) <= 6;
        const di = (y * dst.width + (i * cell + x)) * 4;
        if (isLav || isGrid || a === 0) {
          dst.pixels[di] = 0; dst.pixels[di + 1] = 0; dst.pixels[di + 2] = 0; dst.pixels[di + 3] = 0;
        } else {
          dst.pixels[di] = r; dst.pixels[di + 1] = g; dst.pixels[di + 2] = b; dst.pixels[di + 3] = a;
        }
      }
    }
  }
  encodePNG(dst, path.join(OUT_TEX_DIR, 'buttons.png'));
  console.log(`Button sprites generated: buttons.png (${dst.width}x${dst.height}, 10 icons)`);
}

function buildGithubIcon() {
  const srcPath = '/home/andre-ste/balatro-psp/assets_raw/github_raw.png';
  if (!fs.existsSync(srcPath)) return;
  const src = decodePNG(srcPath);
  const dstSize = 24;
  const tmp = { width: dstSize, height: dstSize, pixels: new Uint8Array(dstSize * dstSize * 4) };
  resizeRegionInto(src, 0, 0, src.width, src.height, tmp, 0, 0, dstSize, dstSize);
  // Convert dark opaque Octocat mark into crisp white icon for dark Balatro buttons
  for (let i = 0; i < tmp.pixels.length; i += 4) {
    const r = tmp.pixels[i], g = tmp.pixels[i + 1], b = tmp.pixels[i + 2], a = tmp.pixels[i + 3];
    const lum = (r + g + b) / 3;
    if (a > 40 && lum < 160) {
      tmp.pixels[i] = 245;
      tmp.pixels[i + 1] = 245;
      tmp.pixels[i + 2] = 240;
      tmp.pixels[i + 3] = a;
    } else {
      tmp.pixels[i] = 0; tmp.pixels[i + 1] = 0; tmp.pixels[i + 2] = 0; tmp.pixels[i + 3] = 0;
    }
  }
  encodePNG(tmp, path.join(OUT_TEX_DIR, 'github.png'));
  console.log(`GitHub icon generated: github.png (${dstSize}x${dstSize})`);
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

// Generate PSP XMB ICON0.PNG (144x80) and PIC1.PNG (480x272)
buildXmbAssets();
buildButtonSprites();
buildGithubIcon();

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
