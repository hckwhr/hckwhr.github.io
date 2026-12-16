import type { Live2DWidgetConfig, SpineModelConfig } from "../types/pioConfig";

// 看板娘已禁用（用户不喜欢二次元风），且已从布局层移除挂载；
// 配置保留仅为兼容类型与导入，模型路径与示例文案已清空，勿重新启用示例素材。
export const spineModelConfig: SpineModelConfig = {
	enable: false,
	model: {
		path: "",
		scale: 1.0,
		x: 0,
		y: 0,
	},
	position: {
		corner: "bottom-left",
		offsetX: 0,
		offsetY: 0,
	},
	size: {
		width: 135,
		height: 165,
	},
	interactive: {
		enabled: false,
		clickAnimations: [],
		clickMessages: [],
		messageDisplayTime: 3000,
		idleAnimations: [],
		idleInterval: 8000,
	},
	responsive: {
		hideOnMobile: true,
		mobileBreakpoint: 768,
	},
	zIndex: 1000,
	opacity: 1.0,
};

export const live2dWidgetConfig: Live2DWidgetConfig = {
	enable: false,
	model: [],
	position: "bottom-left" as const,
	size: { width: 200, height: 200 },
	primaryColor: "var(--l2d-msg-bg)",
	transitionDuration: 1500,
	transitionType: "slide" as const,
	menus: {
		items: [],
		align: "right" as const,
	},
	tips: {
		enable: false,
		welcomeMessage: [],
		messages: [],
		duration: 3000,
		interval: 6000,
		offset: {
			x: 0,
			y: 0,
		},
	},
	responsive: {
		hideOnMobile: true,
		mobileBreakpoint: 768,
	},
};
