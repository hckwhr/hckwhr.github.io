// 构建后压缩 dist 内的 jpg/webp（只动构建产物，不碰 public 原图）；
// 压缩后不更小则保留原文件。png 跳过（多为图标/截图，避免画质风险）。
import { readdir, readFile, writeFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { join, extname } from "node:path";
import sharp from "sharp";

const root = fileURLToPath(new URL("../dist/", import.meta.url));
let before = 0, after = 0, count = 0;
async function walk(dir) {
	for (const e of await readdir(dir, { withFileTypes: true })) {
		const p = join(dir, e.name);
		if (e.isDirectory()) { await walk(p); continue; }
		const ext = extname(e.name).toLowerCase();
		if (ext !== ".jpg" && ext !== ".jpeg" && ext !== ".webp") continue;
		const buf = await readFile(p);
		if (buf.length < 30 * 1024) continue;
		try {
			const img = sharp(buf);
			const out = ext === ".webp"
				? await img.webp({ quality: 80 }).toBuffer()
				: await img.jpeg({ quality: 80, mozjpeg: true }).toBuffer();
			before += buf.length;
			if (out.length < buf.length) { await writeFile(p, out); after += out.length; count++; }
			else after += buf.length;
		} catch { /* 单张失败不影响构建 */ }
	}
}
await walk(root);
console.log(`[compress-images] ${count} files, ${(before/1024).toFixed(0)}KB -> ${(after/1024).toFixed(0)}KB`);
