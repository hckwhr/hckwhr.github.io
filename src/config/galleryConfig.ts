import type { GalleryConfig } from "@/types/galleryConfig";

// 相册配置：暮光风景与项目图集（图片在 public/gallery/<id>/ 下）
export const galleryConfig: GalleryConfig = {
	albums: [
		{
			id: "twilight",
			name: "暮光风景",
			description: "暮城日落、银河之下、极光河畔、晚霞与极光夜空。",
			location: "",
			date: "2026-12-16",
			tags: ["壁纸", "暮光"],
		},
		{
			id: "projects",
			name: "项目图集",
			description: "电赛工程、开发模板与 FPGA 项目的封面和实物照片。",
			location: "",
			date: "2026-12-16",
			tags: ["项目"],
		},
	],
	columnWidth: 240,
};
