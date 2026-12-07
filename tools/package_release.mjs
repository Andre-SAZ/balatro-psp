#!/usr/bin/env node
// Packages build/EBOOT.PBP + build/assets/ (excluding xmb/) into a clean
// ready-to-play ZIP archive at build/Balatro-PSP-<version>.zip.

import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';

const version = process.argv[2] || 'v1.3.1';
const rootDir = process.cwd();
const buildDir = path.join(rootDir, 'build');
const ebootPath = path.join(buildDir, 'EBOOT.PBP');
const assetsDir = path.join(buildDir, 'assets');
const outZipPath = path.join(buildDir, `Balatro-PSP-${version}.zip`);

if (!fs.existsSync(ebootPath)) {
    console.error(`Missing ${ebootPath}. Run 'cmake --build build' first.`);
    process.exit(1);
}
if (!fs.existsSync(assetsDir)) {
    console.error(`Missing ${assetsDir}. Run 'cmake --build build' first.`);
    process.exit(1);
}

// CRC-32 table
const crcTable = new Uint32Array(256);
for (let i = 0; i < 256; ++i) {
    let c = i;
    for (let k = 0; k < 8; ++k) {
        c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
    }
    crcTable[i] = c >>> 0;
}
function crc32(buf) {
    let c = 0xffffffff;
    for (let i = 0; i < buf.length; ++i) {
        c = crcTable[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
    }
    return (c ^ 0xffffffff) >>> 0;
}

function dosDateTime(date) {
    const year = Math.max(1980, date.getFullYear()) - 1980;
    const dosDate = (year << 9) | ((date.getMonth() + 1) << 5) | date.getDate();
    const dosTime = (date.getHours() << 11) | (date.getMinutes() << 5) | (date.getSeconds() >> 1);
    return { dosDate, dosTime };
}

function collectFiles(dir, prefix, list) {
    const entries = fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name));
    for (const ent of entries) {
        const full = path.join(dir, ent.name);
        const rel = `${prefix}/${ent.name}`;
        if (ent.isDirectory()) {
            // Skip xmb/ because ICON0.PNG and PIC1.PNG are already embedded in EBOOT.PBP
            if (rel === 'BALATRO_PSP/assets/xmb') {
                // Only ICON0.PNG is needed at runtime (used as the Saved Data icon)
                const icon = path.join(full, 'ICON0.PNG');
                if (fs.existsSync(icon)) list.push({ full: icon, rel: rel + '/ICON0.PNG' });
                continue;
            }
            collectFiles(full, rel, list);
        } else if (ent.isFile()) {
            list.push({ full, rel });
        }
    }
}

const files = [{ full: ebootPath, rel: 'BALATRO_PSP/EBOOT.PBP' }];
collectFiles(assetsDir, 'BALATRO_PSP/assets', files);

const localChunks = [];
const centralChunks = [];
let offset = 0;

for (const f of files) {
    const raw = fs.readFileSync(f.full);
    const stat = fs.statSync(f.full);
    const { dosDate, dosTime } = dosDateTime(stat.mtime);
    const nameBuf = Buffer.from(f.rel, 'utf8');
    const crc = crc32(raw);

    // Use STORE for already-compressed formats (.png, .ogg), DEFLATE for others
    const ext = path.extname(f.full).toLowerCase();
    const useStore = ext === '.png' || ext === '.ogg';
    const method = useStore ? 0 : 8;
    const comp = useStore ? raw : zlib.deflateRawSync(raw, { level: 6 });

    const localHdr = Buffer.alloc(30);
    localHdr.writeUInt32LE(0x04034b50, 0);
    localHdr.writeUInt16LE(20, 4);
    localHdr.writeUInt16LE(0x0800, 6); // UTF-8
    localHdr.writeUInt16LE(method, 8);
    localHdr.writeUInt16LE(dosTime, 10);
    localHdr.writeUInt16LE(dosDate, 12);
    localHdr.writeUInt32LE(crc, 14);
    localHdr.writeUInt32LE(comp.length, 18);
    localHdr.writeUInt32LE(raw.length, 22);
    localHdr.writeUInt16LE(nameBuf.length, 26);
    localHdr.writeUInt16LE(0, 28);

    localChunks.push(localHdr, nameBuf, comp);

    const centralHdr = Buffer.alloc(46);
    centralHdr.writeUInt32LE(0x02014b50, 0);
    centralHdr.writeUInt16LE(20, 4);
    centralHdr.writeUInt16LE(20, 6);
    centralHdr.writeUInt16LE(0x0800, 8);
    centralHdr.writeUInt16LE(method, 10);
    centralHdr.writeUInt16LE(dosTime, 12);
    centralHdr.writeUInt16LE(dosDate, 14);
    centralHdr.writeUInt32LE(crc, 16);
    centralHdr.writeUInt32LE(comp.length, 20);
    centralHdr.writeUInt32LE(raw.length, 24);
    centralHdr.writeUInt16LE(nameBuf.length, 28);
    centralHdr.writeUInt16LE(0, 30);
    centralHdr.writeUInt16LE(0, 32);
    centralHdr.writeUInt16LE(0, 34);
    centralHdr.writeUInt16LE(0, 36);
    centralHdr.writeUInt32LE(0, 38);
    centralHdr.writeUInt32LE(offset, 42);

    centralChunks.push(centralHdr, nameBuf);
    offset += localHdr.length + nameBuf.length + comp.length;
}

const centralBuf = Buffer.concat(centralChunks);
const eocd = Buffer.alloc(22);
eocd.writeUInt32LE(0x06054b50, 0);
eocd.writeUInt16LE(0, 4);
eocd.writeUInt16LE(0, 6);
eocd.writeUInt16LE(files.length, 8);
eocd.writeUInt16LE(files.length, 10);
eocd.writeUInt32LE(centralBuf.length, 12);
eocd.writeUInt32LE(offset, 16);
eocd.writeUInt16LE(0, 20);

const zipBuf = Buffer.concat([...localChunks, centralBuf, eocd]);
fs.writeFileSync(outZipPath, zipBuf);

console.log(`Created ${outZipPath} (${(zipBuf.length / (1024 * 1024)).toFixed(2)} MB, ${files.length} files)`);
