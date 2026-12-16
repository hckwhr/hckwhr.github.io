import type { FriendLink, FriendsPageConfig } from "../types/friendsConfig";

// 可以在src/content/spec/friends.mdx中编写友链页面下方的自定义内容

// 友链页面配置
export const friendsPageConfig: FriendsPageConfig = {
	title: "友链",
	description: "朋友们的站点",
	showCustomContent: true,
	showComment: true,
	randomizeSort: false,
};

// 友链配置（imgurl 留空表示暂无头像，拿到对方头像链接后补上）
export const friendsConfig: FriendLink[] = [
	{
		title: "梅雪的博客",
		imgurl: "",
		desc: "FPGA、嵌入式与电赛记录",
		siteurl: "https://yzsnow.github.io/",
		tags: ["FPGA", "嵌入式"],
		weight: 10,
		enabled: true,
	},
	{
		title: "中北大学青年媒体中心",
		imgurl: "",
		desc: "校园媒体",
		siteurl: "https://nuc-ymc.com/",
		tags: ["校园媒体"],
		weight: 9,
		enabled: true,
	},
];

// 获取启用的友链并进行排序
export const getEnabledFriends = (): FriendLink[] => {
	const friends = friendsConfig.filter((friend) => friend.enabled);
	if (friendsPageConfig.randomizeSort) {
		return friends.sort(() => Math.random() - 0.5);
	}
	return friends.sort((a, b) => b.weight - a.weight);
};
