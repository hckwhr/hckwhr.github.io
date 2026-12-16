import type { AnnouncementConfig } from "../types/announcementConfig";

export const announcementConfig: AnnouncementConfig = {
	title: "站点公告",
	content: "电赛工程、开发模板和课程资料已整理好，欢迎翻阅。",
	closable: true,
	link: {
		enable: true,
		text: "学习资料",
		url: "/study/",
		external: false,
	},
};
