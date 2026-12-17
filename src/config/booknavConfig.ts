import type { BooknavGroup, BooknavPageConfig } from "../types/booknavConfig";

// 书签导航未启用（导航入口已关闭）；页面开关在 siteConfig.ts 的 pages.booknav。
export const booknavPageConfig: BooknavPageConfig = {
	title: "书签导航",
	description: "",
	favicon: {
		enabled: true,
		api: "https://a.favicon.im/{domain}",
	},
};

export const booknavConfig: BooknavGroup[] = [
	{
		id: "mine",
		name: "我的站点",
		icon: "material-symbols:link",
		desc: "红尘客的项目与站点",
		weight: 100,
		items: [
			{
				title: "GitHub",
				url: "https://github.com/hckwhr",
				desc: "@hckwhr",
				icon: "fa7-brands:github",
				weight: 10,
			},
			{
				title: "中北大学青年媒体中心",
				url: "https://nuc-ymc.com/",
				desc: "校园媒体",
				weight: 9,
			},
			{
				title: "梅雪的博客",
				url: "https://yzsnow.github.io/",
				desc: "FPGA、嵌入式与电赛记录",
				weight: 8,
			},
		],
	},
];
