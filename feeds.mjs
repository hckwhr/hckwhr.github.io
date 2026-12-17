import { readFileSync, writeFileSync } from "node:fs";
import { runInNewContext } from "node:vm";

const posts = runInNewContext(readFileSync("posts.js", "utf8") + "\nposts").sort((a,b) => b.date.localeCompare(a.date));
const site = "https://hckwhr.github.io/";
const title = "红尘客的博客";
const escape = s => s.replaceAll("&","&amp;").replaceAll("<","&lt;").replaceAll(">","&gt;");
const link = post => site + "#post/" + encodeURIComponent(post.id);
const date = post => post.date + "T00:00:00+08:00";
function save(name, text) {
  writeFileSync(name, '<?xml version="1.0" encoding="UTF-8"?>\n' + text + "\n");
}
save("rss.xml", `<rss version="2.0"><channel>
<title>${title}</title><link>${site}</link><description>嵌入式、电赛和信号处理</description><language>zh-CN</language>
${posts.map(p => `<item><title>${escape(p.title)}</title><link>${link(p)}</link><guid>${link(p)}</guid><pubDate>${new Date(date(p)).toUTCString()}</pubDate><description>${escape(p.summary)}</description></item>`).join("\n")}
</channel></rss>`);
save("atom.xml", `<feed xmlns="http://www.w3.org/2005/Atom">
<title>${title}</title><link rel="self" href="${site}atom.xml"/><link href="${site}"/>
<id>${site}</id><updated>${date(posts[0])}</updated><author><name>红尘客</name></author>
${posts.map(p => `<entry><title>${escape(p.title)}</title><id>${link(p)}</id><link href="${link(p)}"/><updated>${date(p)}</updated><summary>${escape(p.summary)}</summary></entry>`).join("\n")}
</feed>`);
save("sitemap.xml", `<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">
${["","study/"].map(p => `<url><loc>${site}${p}</loc></url>`).join("\n")}
</urlset>`);
