#!/usr/bin/env node
import cp from 'child_process';
import fs from 'fs';

const APK = '/home/andre-ste/Balatro_1.9.apk';
const OUT = '/home/andre-ste/balatro-psp/src/core/joker_catalog.hpp';

const gameLua = cp.execSync(`bsdtar -xOf "${APK}" assets/game.lua`, { maxBuffer: 25 * 1024 * 1024 }).toString();
const locLua = cp.execSync(`bsdtar -xOf "${APK}" assets/localization/en-us.lua`, { maxBuffer: 25 * 1024 * 1024 }).toString();

// Parse localized descriptions for Jokers from en-us.lua
const locDescs = new Map();
const jokerLocStart = locLua.indexOf('Joker={');
if (jokerLocStart >= 0) {
  const section = locLua.slice(jokerLocStart, jokerLocStart + 180000);
  const re = /(j_[a-z0-9_]+)\s*=\s*\{[\s\S]*?text\s*=\s*\{([\s\S]*?)\n\s*\}/g;
  let m;
  while ((m = re.exec(section)) !== null) {
    const key = m[1];
    const rawLines = [];
    const strRe = /"((?:[^"\\]|\\.)*)"/g;
    let sm;
    while ((sm = strRe.exec(m[2])) !== null) {
      rawLines.push(sm[1]);
    }
    if (rawLines.length > 0 && !locDescs.has(key)) {
      locDescs.set(key, rawLines.join(' '));
    }
  }
}

function cleanDesc(raw, cfg) {
  if (!raw) return 'Special Joker effect';
  let s = raw
    .replace(/\{[^}]*\}/g, '')
    .replace(/\\"/g, '"')
    .replace(/\s+/g, ' ')
    .trim();

  // Substitute #1#, #2#, #3# with extracted config values where available
  const vals = [];
  if (cfg.mult) vals.push(String(cfg.mult));
  if (cfg.t_mult) vals.push(String(cfg.t_mult));
  if (cfg.t_chips) vals.push(String(cfg.t_chips));
  if (cfg.Xmult) vals.push(String(cfg.Xmult));
  if (cfg.s_mult) vals.push(String(cfg.s_mult));
  if (cfg.extraNum !== null) vals.push(String(cfg.extraNum));
  if (cfg.chips) vals.push(String(cfg.chips));
  if (cfg.dollars) vals.push(String(cfg.dollars));
  if (cfg.h_size) vals.push(String(cfg.h_size));
  if (cfg.d_size) vals.push(String(cfg.d_size));
  if (cfg.type) vals.push(cfg.type);
  if (cfg.suit) vals.push(cfg.suit);

  s = s.replace(/#(\d+)#/g, (_, idx) => {
    const i = Number(idx) - 1;
    return vals[i] !== undefined ? vals[i] : '?';
  });

  // Trim to fit nicely in PSP 480x272 tooltip
  if (s.length > 62) {
    s = s.slice(0, 59).trimEnd() + '...';
  }
  return s;
}

function toEnumName(key) {
  // Preserve exact existing enum names for compatibility with tests/code
  const aliases = {
    j_joker: 'Joker',
    j_greedy_joker: 'GreedyJoker',
    j_lusty_joker: 'LustyJoker',
    j_wrathful_joker: 'WrathfulJoker',
    j_gluttenous_joker: 'GluttonousJoker',
    j_jolly: 'JollyJoker',
    j_zany: 'ZanyJoker',
    j_sly: 'SlyJoker',
    j_half: 'HalfJoker',
    j_banner: 'Banner',
    j_mystic_summit: 'MysticSummit',
    j_fibonacci: 'Fibonacci',
    j_scary_face: 'ScaryFace',
    j_abstract: 'AbstractJoker',
    j_even_steven: 'EvenSteven',
    j_odd_todd: 'OddTodd',
    j_acrobat: 'Acrobat',
    j_duo: 'TheDuo',
    j_trio: 'TheTrio',
  };
  if (aliases[key]) return aliases[key];
  return 'J_' + key.slice(2).split('_').map(w => w ? (w[0].toUpperCase() + w.slice(1)) : '').join('');
}

function escCpp(str) {
  return str.replace(/\\/g, '\\\\').replace(/"/g, '\\"');
}

const jokers = [];
for (const line of gameLua.split(/\r?\n/)) {
  const m = line.match(/^\s*(j_[a-z0-9_]+)\s*=\s*\{(.+)\},?\s*$/);
  if (!m) continue;
  const key = m[1];
  const body = m[2];
  if (!body.includes('set = "Joker"') && !body.includes("set = 'Joker'")) continue;

  const order = +(body.match(/order\s*=\s*(\d+)/)?.[1] || 0);
  const name = body.match(/name\s*=\s*"([^"]+)"/)?.[1] || key;
  const cost = +(body.match(/cost\s*=\s*(\d+)/)?.[1] || 4);
  const rarity = +(body.match(/rarity\s*=\s*(\d+)/)?.[1] || 1);
  const posM = body.match(/pos\s*=\s*\{\s*x\s*=\s*(\d+)\s*,\s*y\s*=\s*(\d+)\s*\}/);
  const x = posM ? +posM[1] : 0;
  const y = posM ? +posM[2] : 0;

  const cfgBlock = body.match(/config\s*=\s*\{(.+)\}/)?.[1] || '';
  const numField = (f) => {
    const mm = cfgBlock.match(new RegExp(`\\b${f}\\s*=\\s*(-?\\d+(?:\\.\\d+)?)`));
    return mm ? Number(mm[1]) : 0;
  };
  const strField = (f) => {
    const mm = cfgBlock.match(new RegExp(`\\b${f}\\s*=\\s*['"]([^'"]+)['"]`));
    return mm ? mm[1] : '';
  };

  const extraNumM = cfgBlock.match(/\bextra\s*=\s*(-?\d+(?:\.\d+)?)/);
  const cfg = {
    mult: numField('mult'),
    chips: numField('chips'),
    t_mult: numField('t_mult'),
    t_chips: numField('t_chips'),
    Xmult: numField('Xmult') || numField('x_mult'),
    s_mult: numField('s_mult'),
    dollars: numField('dollars'),
    h_size: numField('h_size'),
    d_size: numField('d_size'),
    extraNum: extraNumM ? Number(extraNumM[1]) : null,
    type: strField('type'),
    suit: strField('suit'),
  };

  const desc = cleanDesc(locDescs.get(key), cfg);
  jokers.push({
    order,
    key,
    enumName: toEnumName(key),
    name,
    desc,
    cost,
    rarity,
    x,
    y,
    cfg,
  });
}

jokers.sort((a, b) => a.order - b.order);

let out = `// Auto-generated from Balatro 1.9 game.lua + en-us.lua (${jokers.length} Jokers)
#pragma once

#include <array>
#include <cstdint>

namespace balatro {

enum class JokerId : uint16_t {
`;

for (let i = 0; i < jokers.length; i++) {
  out += `    ${jokers[i].enumName} = ${i},\n`;
}
out += `    Count = ${jokers.length}\n};\n\n`;

out += `struct JokerDef {
    JokerId id;
    const char* key;
    const char* name;
    const char* description;
    int cost;
    int rarity; // 1=Common, 2=Uncommon, 3=Rare, 4=Legendary
    int spriteCol;
    int spriteRow; // 0..7 => jokers_0.png, 8..15 => jokers_1.png (row - 8)
    int paramChips;
    int paramMult;
    float paramXMult;
    int paramExtra;
};

inline constexpr std::array<JokerDef, static_cast<std::size_t>(JokerId::Count)> kJokerDefs = {{
`;

for (const j of jokers) {
  const pChips = Math.round(j.cfg.t_chips || j.cfg.chips || 0);
  const pMult = Math.round(j.cfg.t_mult || j.cfg.mult || j.cfg.s_mult || 0);
  const pXMult = (j.cfg.Xmult || 1.0).toFixed(2);
  const pExtra = Math.round(j.cfg.extraNum ?? j.cfg.dollars ?? j.cfg.h_size ?? j.cfg.d_size ?? 0);
  out += `    {JokerId::${j.enumName}, "${escCpp(j.key)}", "${escCpp(j.name)}", "${escCpp(j.desc)}", ${j.cost}, ${j.rarity}, ${j.x}, ${j.y}, ${pChips}, ${pMult}, ${pXMult}f, ${pExtra}},\n`;
}

out += `}};

} // namespace balatro
`;

fs.writeFileSync(OUT, out);
console.log(`Generated ${OUT} with ${jokers.length} Jokers.`);
console.log('Sample descriptions:');
for (const idx of [0, 5, 10, 30, 60, 100, 130, 145, 149]) {
  const j = jokers[idx];
  console.log(`  #${j.order} ${j.name} (${j.x},${j.y}) $${j.cost} R${j.rarity}: ${j.desc}`);
}
