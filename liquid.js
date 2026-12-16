// Only the optical layer is a canvas. Links remain accessible without WebGPU.
async function mountGlass() {
  if (!navigator.gpu) return;
  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) return;
  const { Scene, Container, Glass, WebGpuGlassCore } = await import("./vendor/liquid-dom/index.js");
  const device = await adapter.requestDevice();
  const nav = document.querySelector("nav");
  function configure() {
    container.blur = Number(preference("glassBlur",5));
    container.thickness = Number(preference("refraction",18));
    container.tint = { r: .08, g: .23, b: .42, a: Number(preference("tint",32)) / 100 };
  }
  const canvas = document.createElement("canvas");
  canvas.setAttribute("aria-hidden", "true");
  const context = canvas.getContext("webgpu");
  const format = navigator.gpu.getPreferredCanvasFormat();
  context.configure({ device, format });
  const renderer = new WebGpuGlassCore({ device, format });
  const scene = new Scene();
  const container = new Container({
    blur: 5, thickness: 18, spacing: 0,
    tint: { r: 0.08, g: 0.23, b: 0.42, a: 0.32 }
  });
  configure();
  const lens = new Glass({ cornerSmoothing: 0 });
  container.add(lens);
  scene.add(container);

  const crop = document.createElement("canvas");
  const ctx = crop.getContext("2d");
  const wallpaper = document.querySelector(".landscape");
  let texture;
  let frame;
  function paint() {
    const box = nav.getBoundingClientRect();
    const image = wallpaper.getBoundingClientRect();
    if (!box.width || !image.width || !wallpaper.naturalWidth) return;
    const dpr = Math.min(devicePixelRatio, 2);
    const width = Math.round(box.width * dpr);
    const height = Math.round(box.height * dpr);
    const scale = Math.max(image.width / wallpaper.naturalWidth, image.height / wallpaper.naturalHeight);
    const x = (wallpaper.naturalWidth - image.width / scale) / 2 + box.left / scale;
    const y = (wallpaper.naturalHeight - image.height / scale) / 2 + (box.top - image.top) / scale;
    crop.width = canvas.width = width;
    crop.height = canvas.height = height;
    ctx.drawImage(wallpaper, x, y, box.width / scale, box.height / scale, 0, 0, width, height);
    texture?.destroy();
    texture = device.createTexture({
      size: [width, height], format,
      usage: GPUTextureUsage.COPY_DST | GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.RENDER_ATTACHMENT
    });
    device.queue.copyExternalImageToTexture({ source: crop }, { texture }, [width, height]);
    lens.width = box.width;
    lens.height = box.height;
    lens.cornerRadius = box.height / 2;
    renderer.render({ scene, width, height, dpr, outputTexture: context.getCurrentTexture(), backdropTexture: texture });
    if (!canvas.isConnected) nav.prepend(canvas);
  }
  function schedule() {
    cancelAnimationFrame(frame);
    if (wallpaper.complete && wallpaper.naturalWidth) frame = requestAnimationFrame(paint);
  }
  const observer = new ResizeObserver(schedule);
  function fallback() {
    window.removeEventListener("glasschange", refresh);
    observer.disconnect();
    wallpaper.removeEventListener("load", schedule);
    cancelAnimationFrame(frame);
    canvas.remove();
    texture?.destroy();
    renderer.destroy();
  }
  function refresh() {
    configure();
    schedule();
  }
  window.addEventListener("glasschange", refresh);
  device.lost.then(fallback);
  device.addEventListener("uncapturederror", fallback, { once: true });
  wallpaper.addEventListener("load", schedule);
  observer.observe(nav);
  observer.observe(wallpaper);
}
if (location.protocol !== "file:") mountGlass().catch(() => { /* CSS fallback */ });
