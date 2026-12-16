const search = document.querySelector("input");
const statusLine = document.querySelector("#status");
const hint = statusLine.textContent;
search.addEventListener("input", () => {
  const query = search.value.trim().toLowerCase();
  let count = 0;
  for (const course of document.querySelectorAll("article")) {
    const title = course.querySelector("h2").textContent.toLowerCase();
    const match = title.includes(query);
    const files = course.querySelectorAll("li");
    for (const file of files) {
      file.hidden = !match && !file.textContent.toLowerCase().includes(query);
    }
    course.hidden = !course.querySelector("li:not([hidden])");
    course.querySelector("details").open = !match && !course.hidden;
    if (!course.hidden) count++;
  }
  statusLine.textContent = !query ? hint : count ? "找到 " + count + " 门课程，下载包含该课程的全部文件。" : "没有匹配的课程或文件，试试其他关键词。";
});
