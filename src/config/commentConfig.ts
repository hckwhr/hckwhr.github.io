import type { CommentConfig } from "../types/commentConfig";

/**
 * 评论方案：原站没有 Giscus，历史评论是 GitHub Issues
 * （explore.js 按标题「[文章] <id> · <标题>」匹配
 *  api.github.com/repos/hckwhr/hckwhr.github.io/issues）。
 * 为原样保留历史评论，默认启用下方 githubIssuesComment 组件
 * （src/components/comment/GithubIssues.astro），无需 Discussions 与任何 ID。
 * 若以后想换 Giscus：先在仓库开启 Discussions 并到 giscus.app 生成
 * repoId/categoryId 填入下方 giscus，再把 type 改为 "giscus"
 * （此时 Issues 组件自动停用）；ID 未知时切勿编造。
 */
export const githubIssuesComment = {
	enable: true,
	repo: "hckwhr/hckwhr.github.io",
};

export const commentConfig: CommentConfig = {
	// 评论系统类型: none, twikoo, waline, giscus, disqus, artalk
	// "none" 表示不启用第三方评论系统，改用上方 GitHub Issues 历史评论
	type: "none",

	twikoo: {
		envId: "",
		lang: "zh-CN",
		visitorCount: false,
		jsUrl: "https://cdn.jsdelivr.net/npm/twikoo@1.7.14/dist/twikoo.min.js",
		cssUrl: "",
	},

	waline: {
		serverURL: "",
		lang: "zh-CN",
		emoji: [],
		login: "enable",
		visitorCount: false,
	},

	artalk: {
		server: "",
		locale: "zh-CN",
		visitorCount: false,
	},

	giscus: {
		repo: "hckwhr/hckwhr.github.io",
		// 需用户在 giscus.app 生成后填入，未知不得编造
		repoId: "",
		category: "",
		categoryId: "",
		mapping: "title",
		strict: "0",
		reactionsEnabled: "1",
		emitMetadata: "0",
		inputPosition: "top",
		lang: "zh-CN",
		loading: "lazy",
	},

	disqus: {
		shortname: "",
	},
};
