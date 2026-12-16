import type { Favicon } from "@/types/config.ts";

// 使用原站的星形图标，不使用主题示例 favicon。
export const defaultFavicons: Favicon[] = [
	{
		src: "/assets/star.svg",
		sizes: "any",
	},
];
