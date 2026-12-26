const header = document.querySelector(".header");
const toggle = document.getElementById("toggle");
const links = [...document.querySelectorAll("#nav a")];
const sections = links.map((link) => document.querySelector(link.hash));

function toggleNav(open) {
  header.classList.toggle("opened", open);
  toggle.setAttribute("aria-expanded", String(open));
  toggle.querySelector("use").setAttribute("href", open ? "#i-x" : "#i-menu");
}

toggle.addEventListener("click", () => toggleNav(!header.classList.contains("opened")));
toggle.addEventListener("keydown", (event) => {
  if (event.key === "Tab" && !event.shiftKey && header.classList.contains("opened")) {
    event.preventDefault();
    links[0].focus();
  }
});
document.addEventListener("click", (event) => {
  if (!toggle.contains(event.target) && header.classList.contains("opened")) toggleNav(false);
});
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && header.classList.contains("opened")) {
    toggleNav(false);
    toggle.focus();
  }
});
header.addEventListener("focusout", (event) => {
  if (event.relatedTarget && !header.contains(event.relatedTarget)) toggleNav(false);
});

let active;
function trackSection() {
  header.classList.toggle("scrolled", window.scrollY > 32);
  const next = sections.findLastIndex((section) => section.getBoundingClientRect().top < innerHeight * 0.4);
  if (next === active) return;
  active = next;
  links.forEach((link, index) => {
    if (index === active) link.setAttribute("aria-current", "location");
    else link.removeAttribute("aria-current");
  });
}
window.addEventListener("scroll", trackSection, { passive: true });
window.addEventListener("resize", trackSection);
trackSection();
