import {
	type NavBarConfig,
	type NavBarLink,
	type NavBarSearchConfig,
	NavBarSearchMethod,
} from "../types/navBarConfig";

// 导航栏：主页 / 文章（归档·分类·标签）/ 项目 / 相册 / 学习资料 / 友链 / 关于
// 番剧、动态、书签、打赏等入口已移除；页面开关在 siteConfig.ts 的 pages 中。
const getDynamicNavBarConfig = (): NavBarConfig => {
	const links: NavBarLink[] = [];
	links.push(LinkPresets.Home);
	links.push({
		name: "文章",
		url: "#",
		icon: "material-symbols:article",
		children: [LinkPresets.Archive, LinkPresets.Categories, LinkPresets.Tags],
	});
	links.push(LinkPresets.Projects);
	links.push(LinkPresets.Gallery);
	links.push(LinkPresets.Study);
	links.push(LinkPresets.Friends);
	links.push(LinkPresets.About);
	return { links } as NavBarConfig;
};

export const navBarSearchConfig: NavBarSearchConfig = {
	method: NavBarSearchMethod.PageFind,
};

export const LinkPresets: Record<string, NavBarLink> = {
	Home: { name: "主页", url: "/", icon: "material-symbols:home" },
	Archive: { name: "归档", url: "/archive/", icon: "material-symbols:archive" },
	Categories: {
		name: "分类",
		url: "/categories/",
		icon: "material-symbols:folder-open-rounded",
	},
	Tags: { name: "标签", url: "/tags/", icon: "material-symbols:tag-rounded" },
	Projects: {
		name: "项目",
		url: "/projects/",
		icon: "material-symbols:rocket-launch",
		pageKey: "projects",
	},
	Gallery: {
		name: "相册",
		url: "/gallery/",
		icon: "material-symbols:photo-library",
		pageKey: "gallery",
	},
	Study: {
		name: "学习资料",
		url: "/study/",
		icon: "material-symbols:menu-book",
	},
	Friends: {
		name: "友链",
		url: "/friends/",
		icon: "material-symbols:link-2-rounded",
		pageKey: "friends",
	},
	About: { name: "关于", url: "/about/", icon: "material-symbols:person" },
};

export const navBarConfig: NavBarConfig = getDynamicNavBarConfig();
