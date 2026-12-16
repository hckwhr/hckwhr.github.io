/*
 * 旧站哈希路由兼容跳转
 * 旧站是单页应用，链接形如 https://hckwhr.github.io/#post/26h
 * 新站是多页静态站，本脚本把旧哈希链接映射到新路径。
 * 只在首页（/ 或 /index.html）执行，避免误伤文章页内的标题锚点。
 * 需在布局 <head> 最前面引用：<script src="/legacy-redirect.js"></script>
 */
(function () {
  "use strict";

  var path = window.location.pathname;
  if (path !== "/" && path !== "/index.html") return;

  var hash = window.location.hash || "";
  if (hash.length < 2 || hash.charAt(1) === "/") {
    // 无哈希，或形如 #/xxx 的非旧站格式，不处理
    if (hash.length < 2) return;
  }

  // 去掉开头的 # 和结尾的 /，并拆出 ?query 部分
  var raw = hash.slice(1);
  var query = "";
  var qIndex = raw.indexOf("?");
  if (qIndex !== -1) {
    query = raw.slice(qIndex);
    raw = raw.slice(0, qIndex);
  }
  raw = raw.replace(/^\/+/, "").replace(/\/+$/, "");
  if (!raw) return;

  var parts = raw.split("/");
  var head = parts[0].toLowerCase();
  var rest = parts.slice(1).join("/");

  // 旧文章 id → 新站 /posts/<id>/（id 与旧站保持一致）
  var knownPosts = {
    "26h": true,
    "mspm0-24h": true,
    "mspm0g3507": true,
    "mspm0g3519": true,
    "24h": true,
    "fpga-instrument": true,
    "gowin-fpga-toolkit": true,
  };

  // 旧页面 → 新站路径（已按 src/pages 实际路由核对）
  var pageMap = {
    archives: "/archive/",
    archive: "/archive/",
    about: "/about/",
    friends: "/friends/",
    gallery: "/gallery/",
    albums: "/gallery/",
    search: "/search/",
    projects: "/projects/",
    categories: "/categories/",
    tags: "/tags/",
    diary: "/archive/",
    timeline: "/archive/",
    skills: "/about/",
    explore: "/archive/",
    home: "/",
    index: "/",
  };

  var target = null;

  if (head === "post" && rest) {
    // #post/<id>；未知 id 也尝试跳转，找不到会落到新站 404 页
    target = "/posts/" + encodeURIComponent(rest) + "/";
  } else if (knownPosts[head] && !rest) {
    target = "/posts/" + head + "/";
  } else if (head === "page" && /^\d+$/.test(rest)) {
    // #page/<n> → 首页分页 /<n>/（第 1 页就是首页）
    var n = parseInt(rest, 10);
    target = n <= 1 ? "/" : "/" + n + "/";
  } else if (Object.prototype.hasOwnProperty.call(pageMap, head) && !rest) {
    target = pageMap[head];
  }

  if (!target) return; // 不是旧站路由（如普通锚点），不做任何事
  if (target === path && !query) return; // 已在目标页，避免循环

  window.location.replace(target + query);
})();
