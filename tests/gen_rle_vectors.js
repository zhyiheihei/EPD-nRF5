// 生成 tests/rle_vectors.h：把 html/js/rle.js 的编码结果固化成 C 数组，
// 用来验证固件解压实现（EPD/EPD_rle.c）与网页编码器字节一致。
//
// 用法：node tests/gen_rle_vectors.js > tests/rle_vectors.h
const fs = require('fs');
const path = require('path');

const root = path.join(__dirname, '..');
eval(fs.readFileSync(path.join(root, 'html/js/rle.js'), 'utf8'));

function rep(value, count) {
  return new Uint8Array(count).fill(value);
}

// 类文字位图：白底 + 12 组 5 字节点阵图形，尺寸取食品名实际位图 152x20 = 380B
function textBitmap() {
  const bitmap = new Uint8Array(380).fill(0xff);
  const glyph = [0x18, 0x24, 0x42, 0x81, 0x42];
  for (let i = 0; i < 12; i++) bitmap.set(glyph, 20 + i * 30);
  return bitmap;
}

function hex(bytes) {
  return Buffer.from(bytes).toString('hex');
}

function decodedLength(codes) {
  let length = 0;
  for (let i = 0; i < codes.length;) {
    const control = codes[i];
    if (control & 0x80) {
      length += (control & 0x7f) + 3;
      i += 2;
    } else {
      length += control + 1;
      i += control + 2;
    }
  }
  return length;
}

function emitCase(name, data, chunkSize) {
  const chunks = rleCompressMTU(data, chunkSize);
  const lines = [];
  lines.push(`/* ${name}: ${data.length}B -> ${chunks.length} 帧, chunkSize=${chunkSize} */`);
  lines.push(`static const uint8_t ${name}_raw[] = {`);
  lines.push('    ' + Array.from(data).map((b) => '0x' + b.toString(16).padStart(2, '0')).join(', '));
  lines.push('};');
  lines.push(`static const uint8_t ${name}_chunks[][${Math.max(...chunks.map((c) => c.length))}] = {`);
  for (const chunk of chunks) {
    const bytes = Array.from(chunk).map((b) => '0x' + b.toString(16).padStart(2, '0')).join(', ');
    lines.push(`    {${bytes}},`);
  }
  lines.push('};');
  lines.push(`static const uint16_t ${name}_chunk_len[] = {${chunks.map((c) => c.length).join(', ')}};`);
  lines.push(`static const uint16_t ${name}_decoded[] = {${chunks.map(decodedLength).join(', ')}};`);
  lines.push('');
  return lines.join('\n');
}

const out = [];
out.push('/* 自动生成：node tests/gen_rle_vectors.js > tests/rle_vectors.h');
out.push(' * 数据来自 html/js/rle.js（网页参考实现），勿手改。 */');
out.push('#ifndef __RLE_VECTORS_H__');
out.push('#define __RLE_VECTORS_H__');
out.push('');
out.push('#include <stdint.h>');
out.push('');
out.push(emitCase('text380', textBitmap(), 6));
out.push(emitCase('text380_mtu', textBitmap(), 244));
out.push('#endif');
process.stdout.write(out.join('\n') + '\n');
