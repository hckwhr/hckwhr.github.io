(() => {
  const radio = $("#radio");
  const audio = $("#sound");
  const player = $("#player");
  const lyrics = new Map();
  const songs = [{ title: "暮湖序曲", cover: "twilight" }, { title: "月下回声", cover: "moon" }];
  const modes = ["列表循环", "单曲循环", "随机播放"];
  let current = 0, mode = 0, context, analyser, frame, lastLine;
  const canvas = $("#spectrum");
  const ctx = canvas.getContext("2d");
  const bins = new Uint8Array(512);
  const wave = new Uint8Array(1024);

  // Synthesize two short instrumental loops locally on first play.
  function compose(index) {
    const rate = 22050;
    const step = index ? .625 : .75;
    const size = Math.round(rate * step * 32);
    const samples = new Float32Array(size);
    const chords = index ? [[48,55,62,64,71],[43,50,59,62,69],[45,52,60,64,72],[41,48,57,60,67]]
      : [[50,57,64,66,73],[45,52,59,61,64],[47,54,61,62,69],[43,50,57,59,66]];
    for (let beat = 0; beat < 32; beat++) {
      const notes = chords[Math.floor(beat / 8)];
      const pitch = notes[[0,1,2,4,3,2,1,2][beat % 8]];
      const freq = 2 * Math.PI * 440 * 2 ** ((pitch - 69) / 12);
      const start = Math.round(beat * step * rate);
      for (let i = 0; i < rate * 4; i++) {
        const t = i / rate;
        const phase = t * freq;
        const env = .4 * Math.min(1, t * 32) * Math.exp(-1.6 * t) * (1 - t / 4);
        samples[(start + i) % size] += env * (Math.sin(phase) + .22 * Math.sin(phase * 2.002));
      }
    }
    const wav = new DataView(new ArrayBuffer(44 + size * 2));
    for (const [offset, word] of [[0,"RIFF"],[8,"WAVEfmt "],[36,"data"]]) {
      [...word].forEach((c, i) => wav.setUint8(offset + i, c.charCodeAt(0)));
    }
    for (const [offset, n] of [[4,36+size*2],[16,16],[24,rate],[28,rate*2],[40,size*2]]) {
      wav.setUint32(offset,n,true);
    }
    wav.setUint16(20, 1, true); // PCM
    wav.setUint16(22, 1, true); // mono
    wav.setUint16(32, 2, true);
    wav.setUint16(34, 16, true);
    samples.forEach((v,i) => wav.setInt16(44+i*2, Math.max(-1,Math.min(1,v))*32767,true));
    return URL.createObjectURL(new Blob([wav], {type:"audio/wav"}));
  }

  function draw(time) {
    if (audio.paused || document.hidden || reduced) return;
    frame = requestAnimationFrame(draw);
    if (time - draw.last < 42) return;
    draw.last = time;
    analyser.getByteFrequencyData(bins);
    const bass = (bins[2]+bins[3]+bins[4]+bins[5])/1020;
    sky.style.setProperty("--beat", bass.toFixed(2));
    if ($(".console").hidden) return;
    analyser.getByteTimeDomainData(wave);
    ctx.clearRect(0,0,720,96);
    ctx.fillStyle = "#81d6ffac";
    for (let i = 0; i < 90; i++) {
      const h = 2 + bins[Math.floor(400 ** (i / 90))] * .32;
      ctx.fillRect(i * 8, 96 - h, 4, h);
    }
    ctx.beginPath();
    ctx.strokeStyle = "#f5fcff";
    ctx.lineWidth = 2;
    wave.forEach((sample, i) => ctx.lineTo(i * 720 / wave.length, 48 + (sample - 128) * .38));
    ctx.stroke();
  }
  function state() {
    cancelAnimationFrame(frame);
    const playing = !audio.paused;
    player.innerHTML = '<svg viewBox="0 0 24 24">' + (playing ?
      '<path d="M8 5v14m8-14v14" stroke-width="4"/>' : '<path fill="currentColor" d="M6 4v16l13-8z"/>') + '</svg>';
    player.ariaLabel = playing ? "暂停" : "播放";
    radio.classList.toggle("playing", playing);
    if (playing && analyser) frame = requestAnimationFrame(draw);
    else sky.style.setProperty("--beat", 0);
  }
  audio.onplay = audio.onpause = state;
  document.addEventListener("visibilitychange", state);
  function playlist() {
    const queue = $("#queue");
    queue.replaceChildren();
    songs.forEach(({title},i) => {
      const button = document.createElement("button");
      button.textContent = String(i + 1).padStart(2,"0") + "　" + title;
      button.setAttribute("aria-pressed", i === current);
      button.onclick = () => select(i);
      queue.append(button);
    });
  }
  function error() {
    $("#song-note").textContent = "歌曲无法播放，请检查文件格式或选择另一首。";
    expand(true);
  }
  async function play() {
    try {
      if (!context && window.AudioContext) {
        context = new AudioContext();
        analyser = context.createAnalyser();
        analyser.fftSize = wave.length;
        context.createMediaElementSource(audio).connect(analyser).connect(context.destination);
      }
      if (context?.state === "suspended") await context.resume();
      if (!audio.hasAttribute("src")) {
        const song = songs[current];
        song.url ??= compose(current);
        if (song.remote) audio.crossOrigin = "anonymous";
        else audio.removeAttribute("crossorigin");
        audio.src = song.url;
      }
      await audio.play();
    } catch (e) { if (e.name !== "AbortError") error(); }
  }
  function select(i) {
    audio.pause();
    audio.removeAttribute("src");
    audio.load();
    current = (i + songs.length) % songs.length;
    $("#now").textContent = songs[current].title;
    $("#disc").src = "assets/" + (songs[current].cover || "aurora") + ".webp";
    lastLine = undefined;
    $("#song-note").textContent = "可同时选取歌曲和同名 LRC 歌词，仅在本机播放。";
    playlist();
    play();
  }
  function next() {
    select(current + (mode === 2 ? 1 + Math.floor(Math.random() * (songs.length - 1)) : 1));
  }
  audio.onended = next;
  player.onclick = () => audio.paused ? play() : audio.pause();
  $("#skip").onclick = next;
  $("#prev").onclick = () => select(current - 1);
  $("#mode").onclick = e => {
    mode = (mode + 1) % modes.length;
    e.currentTarget.textContent = modes[mode];
    audio.loop = mode === 1;
  };
  const format = t => Math.floor(t / 60) + ":" + String(Math.floor(t % 60)).padStart(2,"0");
  $("#volume").oninput = () => {
    audio.volume = Number($("#volume").value);
    remember("volume", audio.volume);
  };
  $("#volume").value = preference("volume", ".56");
  $("#volume").oninput();
  $("#seek").oninput = e => { if (Number.isFinite(audio.duration)) audio.currentTime = +e.target.value; };
  function update() {
    const time = audio.currentTime;
    const total = Number.isFinite(audio.duration) ? audio.duration : current === 0 ? 24 : current === 1 ? 20 : 0;
    $("#elapsed").textContent = format(time);
    $("#duration").textContent = format(total);
    $("#seek").max = total;
    $("#seek").value = time;
    const lines = lyrics.get(songs[current].title) || [];
    const line = lines.findLastIndex(l => l.time <= time);
    if (line === lastLine) return;
    lastLine = line;
    const box = $("#lyrics");
    box.replaceChildren();
    for (let n = line - 1; n <= line + 1; n++) {
      const el = document.createElement(n === line ? "strong" : "span");
      el.textContent = lines[n]?.text || (n === line ? songs[current].title : "");
      box.append(el);
    }
  }
  audio.ontimeupdate = audio.onloadedmetadata = update;
  $("#add-track").onclick = () => $("#tracks").click();
  $("#tracks").onchange = async e => {
    const files = [...e.target.files];
    e.target.value = "";
    const start = songs.length;
    for (const file of files) {
      const title = file.name.replace(/\.[^.]+$/, "");
      if (/\.lrc$/i.test(file.name)) {
        const lines = [];
        for (const row of (await file.text()).split(/\r?\n/)) {
          for (const m of row.matchAll(/\[(\d+):(\d+(?:\.\d+)?)\]/g)) {
            lines.push({time: Number(m[1])*60 + Number(m[2]), text:row.slice(row.lastIndexOf("]")+1).trim()});
          }
        }
        lyrics.set(title, lines.sort((a,b) => a.time - b.time));
      } else if (file.type.startsWith("audio/") || /\.(flac|wav|ogg|m4a|mp3|aac|opus)$/i.test(file.name)) {
        songs.push({title, url: URL.createObjectURL(file)});
      }
    }
    lastLine = undefined;
    if (songs.length > start) select(start);
    else update();
  };
  function stage(on) {
    document.body.classList.toggle("immersive", on);
    $("#stage").textContent = on ? "退出沉浸" : "沉浸模式";
    for (const el of document.querySelectorAll(".hero,main,footer")) el.inert = on;
  }
  function expand(open) {
    if (!open) stage(false);
    $(".console").hidden = !open;
    $("#expand").setAttribute("aria-expanded", open);
    $("#expand").ariaLabel = open ? "收起播放器" : "展开播放器";
  }
  $("#expand").onclick = () => expand($(".console").hidden);
  $("#fold").onclick = () => expand(false);
  $("#stage").onclick = () => stage(!document.body.classList.contains("immersive"));
  document.addEventListener("keydown", e => {
    if (!dialog.open && e.key === "Escape") expand(false);
  });
  window.addEventListener("hashchange", () => stage(false));
  $("#toggle-lyrics").onclick = e => {
    $("#lyrics").hidden = !$("#lyrics").hidden;
    e.target.textContent = $("#lyrics").hidden ? "显示歌词" : "隐藏歌词";
  };
  $("#hide-radio").onclick = () => {
    expand(false);
    radio.hidden = true;
    $("#music-open").hidden = false;
  };
  radio.hidden = true;
  $("#music-open").hidden = false;
  $("#music-open").onclick = () => {
    radio.hidden = false;
    $("#music-open").hidden = true;
    expand(true);
  };
  $("#remote-list").onclick = () => {
    show("在线歌单", '<label>网易云音乐公开歌单 ID<input id="list-id" inputmode="numeric" placeholder="输入数字 ID"></label><button class="github" id="fetch-list">通过 Meting 加载</button><p role="status" id="list-status"></p>');
    $("#fetch-list").onclick = async e => {
      const id = $("#list-id").value.trim();
      const status = $("#list-status");
      if (!/^\d{1,20}$/.test(id)) { status.textContent = "请输入纯数字歌单 ID"; return; }
      e.target.disabled = true;
      status.textContent = "正在读取公开歌单…";
      try {
        const response = await fetch("https://meting.spr-aachen.com/api?server=netease&type=playlist&id="+id, {signal:AbortSignal.timeout(9000)});
        const remote = (await response.json()).filter(t=>typeof t.url === "string" && t.url.startsWith("https://"));
        if (!remote.length) throw Error();
        for (const t of remote) songs.push({title:String(t.name || t.title || "在线曲目"), url:t.url, remote:true});
        playlist();
        if (status.isConnected) closePanel();
      } catch {
        status.textContent="无法读取公开歌单，可以继续使用内置或本地音乐。";
      } finally { e.target.disabled = false; }
    };
  };
  playlist();
  update();
  state();
})();
