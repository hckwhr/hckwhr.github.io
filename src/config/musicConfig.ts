import type { MusicPlayerConfig } from "../types/musicConfig";

// 音乐播放器配置
// 原站 radio.js 的两首曲目没有音频文件，是浏览器本地合成的器乐循环
// （首次播放时生成 WAV）。这里用 "synth:<序号>" 标记，MusicManager
// 会按原合成逻辑在本地生成同样的音频；封面沿用原站素材。
// 原站「输入网易云歌单 ID 在线加载」在 Firefly 无运行时入口，
// 如需在线歌单，把 mode 改为 "meting" 并填入自己的歌单 id。
export const musicPlayerConfig: MusicPlayerConfig = {
	// 是否在导航栏显示音乐播放器入口
	showInNavbar: true,

	// 是否在侧边栏显示音乐播放器组件
	showInSidebar: true,

	// 使用方式："meting" 使用 Meting API，"local" 使用本地音乐列表
	mode: "local",

	// 默认音量 (0-1)，沿用原站 0.56
	volume: 0.56,

	// 播放模式：'list'=列表循环, 'one'=单曲循环, 'random'=随机播放
	playMode: "list",

	// 合成曲目无歌词
	showLyrics: false,
	showFloatingLyrics: false,

	// Meting API 配置（mode 改为 "meting" 时生效，id 需填自己的歌单）
	meting: {
		api: "https://api.i-meto.com/meting/api?server=:server&type=:type&id=:id&r=:r",
		server: "netease",
		type: "playlist",
		id: "",
		auth: "",
		fallbackApis: [
			"https://api.injahow.cn/meting/?server=:server&type=:type&id=:id",
			"https://api.moeyao.cn/meting/?server=:server&type=:type&id=:id",
		],
	},

	local: {
		playlist: [
			{
				name: "暮湖序曲",
				artist: "本地合成",
				url: "synth:0",
				cover: "/assets/scenes/twilight.webp",
				lrc: "",
			},
			{
				name: "月下回声",
				artist: "本地合成",
				url: "synth:1",
				cover: "/assets/scenes/moon.webp",
				lrc: "",
			},
		],
	},
};
