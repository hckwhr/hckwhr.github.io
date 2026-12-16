import type { DynamicConfig } from "@/types/dynamicConfig";

// 动态功能未启用（示例动态已删除，导航与侧边栏入口已关闭）；
// 页面开关在 siteConfig.ts 的 pages.dynamic，如需彻底关闭请在那里改。
export const dynamicConfig: DynamicConfig = {
	title: "动态",
	description: "",
	profileUrl: "/about/",
	showComment: false,
	itemsPerPage: 20,
	apiUrl: "/api/dynamic.json",
	memos: {
		enable: false,
		apiUrl: "https://memos.example.com",
		parent: "",
	},
};
