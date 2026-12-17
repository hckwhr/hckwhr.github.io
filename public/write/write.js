const $ = id => document.getElementById(id);
const root = "https://github.com/hckwhr/hckwhr.github.io/";
const fields = ["title","slug","date","category","tags","description","body"];
const key = "writer-draft-v1";
const files = $("files");

function editLink() {
  $("edit").href = root + "edit/main/" + files.value;
}
files.onchange = editLink;
editLink();
fetch("https://api.github.com/repos/hckwhr/hckwhr.github.io/contents/src/content?ref=main")
  .then(r=>r.json()).then(async entries=>{
    for (const dir of entries.filter(d=>["posts","projects"].includes(d.name))) {
      const res = await fetch("https://api.github.com/repos/hckwhr/hckwhr.github.io/contents/src/content/" + dir.name + "?ref=main");
      if (!res.ok) continue;
      const group = document.createElement("optgroup");
      group.label = dir.name === "posts" ? "文章" : "项目";
      for (const f of await res.json()) {
        if (/^[^/]+\.mdx?$/i.test(f.name))
          group.append(new Option(f.name.replace(/\.mdx?$/i,""), f.path.split("/").map(encodeURIComponent).join("/")));
      }
      files.append(group);
    }
  }).catch(()=>{ /* The folder link remains available when GitHub is offline. */ });

function today() {
  const d = new Date();
  return new Date(+d - d.getTimezoneOffset()*60000).toISOString().slice(0,10);
}
$("date").value = today();
try {
  const draft = JSON.parse(localStorage.getItem(key) || "{}");
  for (const id of fields) if (typeof draft[id] === "string") $(id).value = draft[id];
} catch { $("saved").textContent = "浏览器未允许本地存储，请及时复制。"; }
const form = document.querySelector("form");
form.oninput = () => {
  $("transfer").hidden = true;
  try {
    localStorage.setItem(key, JSON.stringify(Object.fromEntries(fields.map(id => [id,$(id).value]))));
    $("saved").textContent = "已保存到此浏览器";
  } catch { $("saved").textContent = "本机保存失败，请及时复制。"; }
};
form.onsubmit = async event => {
  event.preventDefault();
  const slug = $("slug").value;
  if (!$("title").value.trim() || !$("body").value.trim()) {
    $("saved").textContent = "请填写标题和正文。";
    return;
  }
  const info = {
    title: $("title").value.trim(), slug, published: $("date").value, author:"红尘客",
    category: $("category").value.trim(), description: $("description").value.trim(),
    tags: $("tags").value.split(/[,，]/).map(t=>t.trim()).filter(Boolean), draft:false
  };
  const article = ["---", ...Object.entries(info).map(([k,v]) =>
    k + ": " + (k === "published" ? v : JSON.stringify(v))), "---", "", $("body").value.trim(), ""].join("\n");
  $("output").value = article;
  $("create").href = root + "new/main/src/content/posts?filename=" + slug + ".md";
  $("transfer").hidden = false;
  try {
    await navigator.clipboard.writeText(article);
    $("saved").textContent = "已复制，下一步到 GitHub 粘贴并提交。";
  } catch {
    $("output").select();
    $("saved").textContent = "请长按选中的内容复制。";
  }
};
$("clear").onclick = () => {
  if (!confirm("清空此设备上的这篇草稿？")) return;
  form.reset();
  $("date").value = today();
  $("transfer").hidden = true;
  $("output").value = "";
  try { localStorage.removeItem(key); } catch {}
  $("saved").textContent = "本机草稿已清空。";
};
