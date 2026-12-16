import type { SponsorConfig } from "../types/sponsorConfig";

// 打赏已禁用：siteConfig.pages.sponsor = false，文章页按钮与示例收款方式一并清空。
export const sponsorConfig: SponsorConfig = {
	title: "",
	description: "",
	usage: "",
	showSponsorsList: false,
	showComment: false,
	showButtonInPost: false,
	methods: [],
	sponsors: [],
};
