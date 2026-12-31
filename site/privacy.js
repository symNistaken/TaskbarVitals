(() => {
  const html = document.documentElement;
  const themeBtn = document.getElementById("theme-toggle");

  // 1. Site theme toggle (shared preference with index.html)
  const savedTheme = localStorage.getItem("tv-site-theme");
  if (savedTheme === "light" || savedTheme === "dark") {
    html.setAttribute("data-theme", savedTheme);
  }
  themeBtn.addEventListener("click", () => {
    const next = html.getAttribute("data-theme") === "dark" ? "light" : "dark";
    html.setAttribute("data-theme", next);
    localStorage.setItem("tv-site-theme", next);
  });

  document.querySelectorAll(".mobile-nav-panel a").forEach((link) => {
    link.addEventListener("click", () => {
      const details = link.closest("details");
      if (details) details.open = false;
    });
  });
})();
