const links = {
  projects: ["项目展示","电赛源代码、开发模板和 FPGA 工具"],
  skills: ["技能展示","从项目看开发技术"],
  timeline: ["时间线","竞赛、荣誉与项目进展"],
  diary: ["日记","网站更新与开发记录"],
  albums: ["相册","项目图集和暮光风景"],
  study: ["学习资料","课程笔记与文件下载"]
};
const issues = "https://github.com/hckwhr/hckwhr.github.io/issues";
function exploreLinks() {
  return Object.entries(links).map(([id,[name,subtitle]]) =>
    `<a href="${id === "study" ? "study/" : "#" + id}"><strong>${name}</strong><small>${subtitle}</small></a>`).join("");
}

function present(title, html) {
  const section = $("#page");
  document.title = title + " · 郝晨凯的博客";
  const up = Object.hasOwn(links,document.body.dataset.section) ? '<a href="#explore">‹ 返回探索</a>' : "";
  section.innerHTML = `${up}<h2>${title}</h2>${html}`;
  window.scrollTo({top:0,behavior:"instant"});
  updateScroll();
}

function archive() {
  const byDate = [...posts].sort((a,b) => b.date.localeCompare(a.date));
  const years = [...new Set(byDate.map(p => p.date.slice(0,4)))];
  present("归档",years.map(y => {
    const group = byDate.filter(p => p.date.startsWith(y));
    return `<h3>${y}　<small>${group.length} 篇文章</small></h3>` +
      group.map(p => `<div class="record"><time>${p.date.slice(5)}</time><a href="#post/${p.id}">${p.title}</a>
        <div class="tags">${tagLinks(p.tags)}</div></div>`).join("");
  }).join(""));
}

function projects() {
  present("项目展示",`<div class="filters"><button aria-pressed="true">全部</button>${categories.map(c =>
    `<button>${c}</button>`).join("")}</div><div id="project-results">${list(posts)}</div>
    <h3>网站作品</h3>${[...document.querySelectorAll(".right .dsp, .right .ymc-code")].map(a=>a.outerHTML).join("")}`);
  const buttons = document.querySelectorAll(".filters button");
  buttons.forEach((button,i) => button.onclick = () => {
    for (const b of buttons) b.setAttribute("aria-pressed", b === button);
    $("#project-results").innerHTML = list(posts.filter(p => !i || p.category === categories[i-1]));
  });
}

function explorePage(page, value) {
  if (page === "explore") {
    present("探索",`<div class="tiles">${exploreLinks()}</div>`);
  } else if (page === "skills") {
    const groups = [["嵌入式控制",["电子设计竞赛","开发模板"]], ["数字电路与 FPGA",["硬件设计"]], ["开发工具",["开发工具"]]];
    present("技能展示",groups.map(([name,cats]) => {
      const articles = posts.filter(p => cats.includes(p.category));
      const topics = [...new Set(articles.flatMap(p => p.tags))];
      return `<h3>${name} · ${articles.length} 个项目</h3><div class="tags">${tagLinks(topics)}</div>${list(articles)}`;
    }).join("") + '<h3>技能分布</h3>' + tags.map(t=> {
      const n = posts.filter(p=>p.tags.includes(t)).length;
      return `<a class="dist" href="#tag/${t}">${t}<meter min="0" max="${posts.length}" value="${n}"></meter>${n} 篇</a>`;
    }).join(""));
  } else if (page === "timeline") {
    present("时间线",`<h3>竞赛与荣誉</h3>${honors()}<h3>项目发布</h3>${list([...posts].sort((a,b)=>b.date.localeCompare(a.date)))}`);
  } else if (page === "diary") {
    present("日记",`<div class="entry"><time>2026-12-16</time><h3>把博客变成听歌的地方</h3>
      <p>打开右下角的播放器，选一首本地歌曲，就可以看着频谱读文章了。<a href="#gallery">壁纸中心</a>也能导入本地视频。</p></div>
      <div class="entry"><time>2026-12-16</time><h3>24H 的两套实现</h3><p>把 <a href="#post/mspm0-24h">MSPM0G3507 版本</a>和 <a href="#post/24h">STM32 版本</a>放在一起。两套车都要沿着八字赛道行驶，可以对照着看转弯时的传感器处理。</p></div>`);
  } else if (page === "albums") {
    const groups = [
      ["暮光风景",twilightSet],
      ["项目图集",posts.map(p=>({title:p.title,url:"assets/"+(p.photo || p.cover)}))]
    ];
    const selected = groups.find(([name])=>name===value);
    if (!selected) {
      present("相册",`<div class="tiles albums">${groups.map(([name,items]) => `<a href="#albums/${name}"><img src="${items[0].url}" alt="">${name} · ${items.length} 张</a>`).join("")}</div>`);
    } else {
      present(selected[0],`<a href="#albums">全部相册</a><div class="tiles albums">${selected[1].map(w => `<button><img class="zoom" src="${w.url}" alt="${w.title}">${w.title}</button>`).join("")}</div>`);
    }
  } else if (page === "friends") {
    const template = "站点名称：\n站点简介：\n站点链接：\n头像链接：";
    present("友链",`<div class="tiles"><a target="_blank" rel="noopener" href="https://yzsnow.github.io/"><strong>梅雪的博客 ↗</strong><small>FPGA、嵌入式与电赛记录</small></a>
      <a href="https://nuc-ymc.com/" target="_blank" rel="noopener"><strong>中北大学青年媒体中心 ↗</strong><small>校园媒体</small></a></div><h3>申请友链</h3>
      <p>在 GitHub 留下网站信息，提交后我会查看。</p><pre>${template}</pre>
      <a class="github" target="_blank" rel="noopener" href="${issues}/new?title=申请友链&body=${encodeURIComponent(template)}">填写友链申请 ↗</a>`);
  } else if (page === "rss" || page === "atom") {
    const url = "https://hckwhr.github.io/" + page + ".xml";
    present(page.toUpperCase()+" 订阅", `<p>复制订阅地址到阅读器，获取新发布的文章。</p><a href="${page}.xml">${url}</a>
      <button class="github" id="copy">复制地址</button>${list(posts)}`);
    $("#copy").onclick = async e=> {
      try { await navigator.clipboard.writeText(url); $("#copy").textContent = "已复制"; }
      catch { e.target.textContent = "请选中上方地址复制"; }
    };
  } else {
    present("找不到这个页面",'<a href="#top">返回主页</a>');
  }
}

function zoom(img) {
  const set = [...document.querySelectorAll("#page .zoom")];
  const index = set.indexOf(img);
  show(img.alt,`<img id="big" src="${img.src}" alt="${img.alt}">
    <div class="tools"><button>上一张</button><a href="${img.src}" download>下载原图</a><button>下一张</button></div>`);
  const buttons = content.querySelectorAll("button");
  buttons.forEach((btn,i) => {
    btn.hidden = set.length < 2;
    btn.onclick = () => zoom(set[(index + (i ? 1 : -1) + set.length) % set.length]);
  });
}

function counts(p) {
  return `<span data-count="v-${p.id}">浏览量 —</span>　<span data-count="l-${p.id}">点赞 —</span>`;
}
async function counter(id, hit = false) {
  const elements = document.querySelectorAll(`[data-count="${id}"]`);
  const name = id.startsWith("v-") ? "浏览量 " : "点赞 ";
  const key = "visits-" + id;
  const local = Number(preference(key,0)) + Number(hit);
  if (hit) remember(key,local);
  try {
    const res = await fetch(`https://abacus.jasoncameron.dev/${hit?"hit":"get"}/hckwhr-github-io/${id}`, {signal: AbortSignal.timeout(4500)});
    if (!res.ok && res.status !== 404) throw Error();
    const count = res.status === 404 ? 0 : Number((await res.json()).value);
    if (!Number.isFinite(count)) throw Error();
    for (const el of elements) el.textContent = name + count;
  } catch {
    for (const el of elements) el.textContent = name + local + "（本机）";
  }
}
function countCards() {
  for (const el of document.querySelectorAll("#posts [data-count]")) counter(el.dataset.count);
}

function reading(post) {
  const i = posts.indexOf(post);
  const liked = "liked-" + post.id;
  const wordCount = [post.summary,...post.paragraphs,...(post.modules||[]).flat()].join("").replace(/\s/g,"").length;
  $(".reader small").prepend(wordCount+" 字　"+Math.ceil(wordCount/220)+" 分钟　");
  const perma = "https://hckwhr.github.io/#post/" + post.id;
  const thread = "[文章] " + post.id + " · " + post.title;
  const article = $(".reader");
  const label = encodeURIComponent(thread);
  article.insertAdjacentHTML("beforeend",`<div class="credit">作者　郝晨凯　·　发布于 ${post.date}
    <br><a href="${perma}">${perma}</a><br>转载请联系作者并注明出处。</div>
    <div class="tools"><button id="like">♡ 点赞</button><button id="share">复制链接</button></div>
    <div class="tiles adjacent">${[posts[i-1],posts[i+1]].map((p,n) => p ? `<a href="#post/${p.id}"><small>${n?"下一篇":"上一篇"}</small>${p.title}</a>` : "").join("")}</div>
    <h3>文章评论</h3><div id="replies"></div>
    <a class="github" id="comment" href="${issues}/new?title=${label}&body=${encodeURIComponent(perma+"\n\n")}" target="_blank" rel="noopener">在 GitHub 发表评论 ↗</a>`);
  const comments = $("#replies"), btn = $("#comment");
  fetch("https://api.github.com/repos/hckwhr/hckwhr.github.io/issues?state=all&per_page=100")
    .then(r=>r.json()).then(async threads => {
      const t = threads.find(x=>!x.pull_request && x.title === thread);
      if (!t) return;
      btn.href = issues + "/" + Number(t.number);
      btn.textContent = "查看讨论或回复 ↗";
      const replies = await (await fetch("https://api.github.com/repos/hckwhr/hckwhr.github.io/issues/"+Number(t.number)+"/comments")).json();
      for (const r of [t,...replies]) {
        const p = document.createElement("p");
        p.textContent = r.user.login + "　" + (r.body || "").replace(perma,"").trim();
        comments.append(p);
      }
    }).catch(()=>{comments.textContent="暂时无法读取评论，可在 GitHub 中查看。";});
  counter("v-"+post.id,true);
  counter("l-"+post.id);
  const like = $("#like");
  if (preference(liked)) like.textContent = "♥ 已点赞";
  like.onclick = () => {
    if (preference(liked)) return;
    remember(liked,"1");
    like.textContent = "♥ 已点赞";
    counter("l-"+post.id,true);
  };
  $("#share").onclick = async e => {
    try { await navigator.clipboard.writeText(perma); e.target.textContent="已复制"; }
    catch { e.target.textContent="请复制地址栏链接"; }
  };
  const toc = $("#contents");
  toc.hidden = false;
  toc.innerHTML = "<h2>目录</h2>";
  const headings = [...article.querySelectorAll("h3,.module strong")];
  for (const [n,h] of headings.entries()) {
    const b = document.createElement("button");
    b.textContent = (n+1) + "　" + h.textContent;
    b.onclick = () => {
      h.scrollIntoView({block:"start"});
      toc.classList.remove("floating");
    };
    toc.append(b);
  }
  updateScroll();
}

function honors() {
  return `<ul class="honors">
        <li><time>2026</time>FPGA 嵌入式设计大赛<b>全国三等奖</b></li>
        <li><time>2026</time>RoboCup<b>全国三等奖</b></li>
        <li><time>2026</time>中国国际大学生创新大赛 · 主赛道<b>省级金奖</b></li>
        <li><time>2026</time>中国国际大学生创新大赛 · 青年红色筑梦之旅赛道<b>省级银奖</b></li>
        <li><time>2026</time>大学生电子设计竞赛<b>省二等奖</b></li>
        <li><time>2026</time>山西省大学生数学建模竞赛<b>省二等奖</b></li>
        <li><time>2025</time>全国大学生电子设计竞赛<b>省三等奖</b></li>
        <li><span></span>全国大学生数学建模竞赛<b>省二等奖</b></li>
      </ul>`;
}

function menuOpen(open) {
  $(".bar").classList.toggle("show-menu", open);
  $("#menu").setAttribute("aria-expanded", open);
  $("#explore-menu").hidden = true;
}
function chooseTheme() {
  show("切换主题", '<div class="tools"><button data-theme="light">亮色</button><button data-theme="dark">暗色</button><button data-theme="system">跟随系统</button></div>');
  for (const b of content.querySelectorAll("button")) {
    b.setAttribute("aria-pressed", preference("theme") === b.dataset.theme);
    b.onclick = () => { theme(b.dataset.theme); closePanel(); };
  }
}
const appearance = [
  ["hue","主题色相",360,250],["refraction","液态折射强度",48,18],
  ["glassBlur","玻璃模糊度",32,5],["tint","玻璃着色深度",85,32]
];
function repaint() {
  for (const [key,,max,initial] of appearance) {
    const v = Math.max(0, Math.min(max,Number(preference(key,initial))));
    document.body.style.setProperty("--" + key,v);
  }
  document.dispatchEvent(new Event("appearance"));
  window.dispatchEvent(new Event("glasschange"));
}
function settings() {
  show("外观与液态折射",appearance.map(([key,title,max,initial]) =>
    `<label class="setting">${title}<output>${Number(preference(key,initial))}</output>
    <input id="${key}" type="range" min="0" max="${max}" value="${Number(preference(key,initial))}"></label>`).join("") +
    '<div class="tools"><label><input type="checkbox" id="flakes">飘雪特效</label><button id="reset">恢复默认</button><button id="apply">完成</button></div>');
  for (const [key] of appearance) {
    $("#"+key).oninput = e => {
      remember(key,e.target.value);
      e.target.previousElementSibling.value = e.target.value;
      repaint();
    };
  }
  $("#flakes").checked = preference("snow","yes")==="yes";
  $("#flakes").onchange = e => { remember("snow",e.target.checked?"yes":"no"); repaint(); };
  $("#reset").onclick = () => {
    for (const [key,,,v] of appearance) remember(key,v);
    remember("snow","yes");
    repaint();
    settings();
  };
  $("#apply").onclick = closePanel;
}

function translateMenu() {
  const options = {en:"English","zh-TW":"繁體中文","zh-CN":"简体中文",ru:"Русский",ja:"日本語",de:"Deutsch",fr:"Français",es:"Español",tr:"Türkçe",ko:"한국어",th:"ไทย",vi:"Tiếng Việt",id:"Bahasa Indonesia",pt:"Português"};
  show("选择语言", `<p>可用浏览器本地翻译当前页。缺少语言模型时会提供网页翻译链接。</p><div class="tiles">${Object.entries(options).map(([id,n])=>`<button data-lang="${id}">${n}</button>`).join("")}</div>`);
  for (const b of content.querySelectorAll("[data-lang]")) b.onclick = async () => {
    const id = b.dataset.lang;
    if (id === "zh-CN") { location.reload(); return; }
    const lang = {sourceLanguage:"zh", targetLanguage:id};
    const status = $("#content p");
    try {
      if (!window.Translator || await Translator.availability(lang) === "unavailable") throw Error();
      status.textContent = "正在准备本地翻译…";
      const engine = await Translator.create(lang);
      const nodes = document.createTreeWalker($("main"),NodeFilter.SHOW_TEXT);
      const jobs = [];
      while (nodes.nextNode()) {
        const node = nodes.currentNode;
        if (!node.parentElement.closest("[hidden],code,pre") && /[\u3400-\u9fff]/.test(node.data)) jobs.push(node);
      }
      for (const node of jobs) node.data = await engine.translate(node.data);
      engine.destroy();
      closePanel();
    } catch {
      const a = document.createElement("a");
      a.href = "https://translate.google.com/translate?sl=zh-CN&tl=" + id + "&u=" + encodeURIComponent(location.href);
      a.textContent = "在 Google 翻译中查看 · "+options[id]+" ↗";
      a.target="_blank";
      a.rel="noopener";
      a.className="github";
      status.replaceChildren(a);
    }
  };
}

function snow() {
  const c = $("#snow"), ctx = c.getContext("2d");
  let points, raf, last = 0;
  function resize() {
    c.width = innerWidth;
    c.height = innerHeight;
    points = Array.from({length:Math.min(105, Math.ceil(innerWidth * innerHeight/13200))}, () => ({
      x: Math.random()*c.width,y: Math.random()*c.height,r:1+Math.random()**3*4,phase:Math.random()*6.28
    }));
  }
  function draw(t) {
    raf = requestAnimationFrame(draw);
    const dt = Math.min(64,t-last);
    if(dt<32) return;
    last = t;
    ctx.clearRect(0,0,c.width,c.height);
    ctx.fillStyle=document.body.classList.contains("light")?"#b8d9ff":"#fff";
    for (const p of points) {
      p.y = (p.y + dt * (.012 + p.r * .012)) % c.height;
      p.x = (p.x + c.width + Math.sin(t/1400+p.phase)*dt*.013) % c.width;
      ctx.globalAlpha = .45+.26*Math.sin(p.phase+t/2200);
      ctx.beginPath();
      ctx.arc(p.x,p.y,p.r,0,Math.PI*2);
      ctx.fill();
    }
  }
  function refresh() {
    cancelAnimationFrame(raf);
    c.hidden = document.hidden || !moving || preference("snow","yes")!=="yes";
    if (!c.hidden) raf=requestAnimationFrame(draw);
  }
  resize();
  refresh();
  window.addEventListener("resize",resize);
  document.addEventListener("visibilitychange",refresh);
  document.addEventListener("appearance",refresh);
  document.addEventListener("click",e=>{
    if (!moving || !e.clientX) return;
    for (let i=0;i<12;i++) {
      const dot=document.createElement("i");
      dot.className="spark";
      dot.style.left=e.clientX+"px";
      dot.style.top=e.clientY+"px";
      document.body.append(dot);
      dot.animate([{opacity:.92},{opacity:0,transform:`translate(${Math.random()*110-55}px,${Math.random()*94-65}px) rotate(180deg)`}],570).onfinish=()=>dot.remove();
    }
  });
}

function updateScroll() {
  const max = document.documentElement.scrollHeight-innerHeight;
  $("#progress").style.transform = "scaleX("+(max>0?Math.min(1,scrollY/max):0)+")";
  $("#back-top").hidden=scrollY<250;
  $(".bar").classList.toggle("scrolled",scrollY>60);
  $("#mobile-toc").hidden=!document.body.classList.contains("article-open");
  if ($("#contents").hidden) return;
  const headings = [...document.querySelectorAll(".reader h3,.reader .module strong")];
  const n = max-scrollY<10 ? headings.length-1 : Math.max(0,headings.findLastIndex(h=>h.getBoundingClientRect().top<150));
  document.querySelectorAll("#contents button").forEach((b,i)=>b.classList.toggle("current",i===n));
}

function activity(unit="month") {
  const amounts = new Map();
  for(const post of [...posts].reverse()) {
    const key=post.date.slice(0,({year:4,month:7,day:10})[unit]);
    amounts.set(key,(amounts.get(key)||0)+1);
  }
  $("#activity").innerHTML = `<h2>统计</h2><div class="tools">${["year","month","day"].map((k,i)=>`<button data-unit="${k}" aria-pressed="${unit===k}">${"年月日"[i]}</button>`).join("")}</div>
    ${[...amounts].sort().map(([k,n])=>`<div class="dist">${k}<meter value="${n}" max="${posts.length}"></meter>${n}</div>`).join("")}`;
  document.querySelectorAll("[data-unit]").forEach(b=>b.onclick=()=>activity(b.dataset.unit));
}

function startBlog() {
  const loader = $("#loading");
  setTimeout(()=>loader.remove(),1500);
  still.decode().then(()=>loader.remove(),()=>loader.remove());
  repaint();
  snow();
  activity();
  $("#announcement").hidden = preference("notice") === "closed";
  $("#announcement button").onclick=()=>{remember("notice","closed"); $("#announcement").hidden=true;};
  $("#display").onclick=settings;
  $("#translate").onclick=translateMenu;
  $("#menu").onclick=()=>menuOpen(!$(".bar").classList.contains("show-menu"));
  const pop=$("#explore-menu");
  pop.innerHTML=exploreLinks();
  $("#explore").onmouseenter=()=>{ if(!compact.matches) pop.hidden=false; };
  $(".bar").onmouseleave=()=>{pop.hidden=true;};
  document.addEventListener("click",e=>{
    if(!e.target.closest(".bar"))menuOpen(false);
    if(!e.target.closest("#mobile-toc,#contents"))$("#contents").classList.remove("floating");
    const image=e.target.closest(".albums button")?.querySelector("img") || e.target.closest("img.zoom");
    if(image)zoom(image);
  });
  document.addEventListener("keydown",e=>{
    if(e.key==="Escape")menuOpen(false);
    if(dialog.open && $("#big") && ["ArrowLeft","ArrowRight"].includes(e.key))
      content.querySelectorAll("button")[Number(e.key==="ArrowRight")].click();
    if((e.ctrlKey||e.metaKey) && e.key==="k"){
      e.preventDefault();
      location.hash="search";
    }
  });
  window.addEventListener("scroll",updateScroll,{passive:true});
  $("#mobile-toc").onclick=()=>$("#contents").classList.toggle("floating");
  $("#back-top").onclick=()=>window.scrollTo({top:0,behavior:reduced?"instant":"smooth"});
  function uptime(){
    const secs=Math.max(0,Math.floor((Date.now()-Date.parse("2026-12-15T14:59:23Z"))/1000));
    $("#age").textContent=`本站已运行 ${Math.floor(secs/86400)} 天 ${Math.floor(secs%86400/3600)} 时 ${Math.floor(secs%3600/60)} 分 ${secs%60} 秒`;
  }
  uptime();
  setInterval(uptime,1000);
  const lines=["记录电子设计、代码与生活","Stay curious. Keep building.","从一段波形，到一首乐曲。","通信工程 · 中北大学"];
  let line=0,n=lines[0].length,step=-1;
  function tick(){
    if(moving && !document.hidden){
      n+=step;
      $("#motto").textContent=lines[line].slice(0,n);
      if(n===0){line=(line+1)%lines.length;step=1;}
      if(n===lines[line].length)step=-1;
    }
    setTimeout(tick,n===lines[line].length?2600:step>0?100:50);
  }
  if(!reduced)setTimeout(tick,2600);
}
