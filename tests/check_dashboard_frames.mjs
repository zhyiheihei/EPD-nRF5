// 校验网页参考实现的看板帧构造（html/js/main.js 的 sendDashboardBitmap）：
// RLE 开/关两条路径的标志位、offset 累加、末片 CRC 必须符合固件 DASH_BITMAP 约定。
//
// 用法：node tests/check_dashboard_frames.mjs
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const sources = ['html/js/rle.js', 'html/js/main.js']
  .map((file) => fs.readFileSync(path.join(root, file), 'utf8'))
  .join('\n');

// main.js 只声明函数并挂 document.body.onload，不触发界面逻辑；
// 这里把 write()/renderTextBitmap() 换掉，直接拿生成的帧。
const harness = new Function(
  'document',
  `${sources}
  return {
    setRle(value) { rleSupport = value; },
    crc: crc16ccitt,
    decodedLength: rleDecodedLength,
    async capture(bitmap, width, asset, tx, writeOk = true) {
      const frames = [];
      write = async (cmd, data) => { frames.push({ cmd, data: Array.from(data) }); return writeOk; };
      renderTextBitmap = () => new Uint8Array(bitmap);
      await sendDashboardBitmap(tx, asset, '测试', width);
      return frames;
    },
  };`
);

const documentStub = {
  body: {},
  getElementById: (id) => ({ value: id === 'mtusize' ? '20' : '' }),
};

const api = harness(documentStub);

function decode(codes) {
  const out = [];
  for (let i = 0; i < codes.length; ) {
    const control = codes[i];
    if (control & 0x80) {
      const count = (control & 0x7f) + 3;
      for (let k = 0; k < count; k++) out.push(codes[i + 1]);
      i += 2;
    } else {
      const count = control + 1;
      for (let k = 0; k < count; k++) out.push(codes[i + 1 + k]);
      i += 1 + count;
    }
  }
  return out;
}

// write() 拿到的是“协议版本 + 载荷”：flags 在偏移 3，位图数据从偏移 11 开始
function payloadOf(bytes) {
  return bytes.slice(11, bytes[3] & FLAG_END ? bytes.length - 2 : bytes.length);
}

const FLAG_BEGIN = 0x01;
const FLAG_END = 0x02;
const FLAG_RLE = 0x08;

let failures = 0;
function check(name, ok, detail = '') {
  if (!ok) failures++;
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${detail && !ok ? ' — ' + detail : ''}`);
}

// 152x20 = 380B：白底 + 12 组点阵字形，与固件 RLE 夹具同一张图
function textBitmap() {
  const bitmap = new Uint8Array(380).fill(0xff);
  const glyph = [0x18, 0x24, 0x42, 0x81, 0x42];
  for (let i = 0; i < 12; i++) bitmap.set(glyph, 20 + i * 30);
  return bitmap;
}

function inspect(frames, bitmap, width) {
  const header = frames.map((frame) => frame.data);
  const offsets = [];
  const decoded = [];
  for (const [index, bytes] of header.entries()) {
    // write() 已经在载荷前面补了命令字节，所以这里从协议版本开始
    const tx = bytes[1];
    const asset = bytes[2];
    const flags = bytes[3];
    const w = (bytes[4] << 8) | bytes[5];
    const h = bytes[6];
    const total = (bytes[7] << 8) | bytes[8];
    const offset = (bytes[9] << 8) | bytes[10];
    const last = Boolean(flags & FLAG_END);
    const payload = payloadOf(bytes);
    if (index === 0 && !(flags & FLAG_BEGIN)) return { error: '首片没带 BEGIN' };
    if (index > 0 && flags & FLAG_BEGIN) return { error: '非首片带了 BEGIN' };
    if (index < frames.length - 1 && last) return { error: '末片提前出现' };
    if (w !== width || h !== 20 || total !== bitmap.length) return { error: `头部字段异常 ${w}x${h}/${total}` };
    if (tx !== 9 || asset !== 0x10) return { error: 'tx/asset 不一致' };
    if (payload.length > 6) return { error: `单帧载荷 ${payload.length}B 超过 6B 上限` };
    offsets.push(offset);
    decoded.push(...(flags & FLAG_RLE ? decode(payload) : payload));
    if (last) {
      const crc = (bytes[bytes.length - 2] << 8) | bytes[bytes.length - 1];
      if (crc !== api.crc(bitmap)) return { error: '末片 CRC 与原图不符' };
    }
  }
  return { offsets, decoded, flags: header.map((bytes) => bytes[3]) };
}

const bitmap = textBitmap();
const tx = 9;
const width = 152;

api.setRle(false);
const rawFrames = await api.capture(bitmap, width, 0x10, tx);
const raw = inspect(rawFrames, bitmap, width);
check('未协商 RLE 时按裸位图分片', !raw.error, raw.error);
check('裸传帧数 = ceil(380/6)', rawFrames.length === 64, `实际 ${rawFrames.length}`);
check('裸传 offset 逐帧 +6', raw.offsets.every((offset, i) => offset === i * 6));
check('裸传不带 RLE 标志', raw.flags.every((flags) => !(flags & FLAG_RLE)));

api.setRle(true);
const rleFrames = await api.capture(bitmap, width, 0x10, tx);
const compressed = inspect(rleFrames, bitmap, width);
check('协商 RLE 后按压缩码流分片', !compressed.error, compressed.error);
check('压缩帧数少于裸传', rleFrames.length < rawFrames.length, `${rleFrames.length} vs ${rawFrames.length}`);
check('每帧都带 RLE 标志', compressed.flags.every((flags) => flags & FLAG_RLE));
check('offset 按解压后长度累加', compressed.offsets.every((offset, i) => i === 0 || offset === compressed.offsets[i - 1] + api.decodedLength(payloadOf(rleFrames[i - 1].data))));
check('解压拼接回原始位图', compressed.decoded.length === bitmap.length && compressed.decoded.every((byte, i) => byte === bitmap[i]));

// 写入失败必须抛出，否则上层会以为推送成功
let threw = false;
try {
  await api.capture(bitmap, width, 0x10, tx, false);
} catch (error) {
  threw = true;
}
check('write 返回 false 时抛错', threw);

if (failures) {
  console.log(`\n${failures} 个用例失败`);
  process.exit(1);
}
console.log('\nall cases passed');
