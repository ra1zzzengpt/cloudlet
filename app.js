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

const release = document.getElementById("release");
const showRelease = document.getElementById("show-release");
showRelease.hidden = false;
showRelease.addEventListener("click", () => release.showModal());
release.addEventListener("click", (event) => {
  if (event.target !== release) return;
  const { left, right, top, bottom } = release.getBoundingClientRect();
  if (event.clientX < left || event.clientX > right || event.clientY < top || event.clientY > bottom) {
    release.close();
  }
});

const network = document.querySelector(".network");
const packetToggle = document.getElementById("packet-toggle");
packetToggle.hidden = false;
packetToggle.addEventListener("click", () => {
  const paused = network.classList.toggle("paused");
  packetToggle.setAttribute("aria-label", paused ? "Resume packets" : "Pause packets");
  packetToggle.querySelector("path").setAttribute("d", paused ? "M6 4v16l13-8z" : "M8 5v14M16 5v14");
});

// Keep the plain list when motion is disabled or there isn't room to pin the rack.
const roadmap = document.getElementById("roadmap");
const stage = roadmap.querySelector(".roadmap-stage");
const controls = roadmap.querySelector(".module-controls");
const bays = [...roadmap.querySelectorAll(".bay")];
const motion = matchMedia("(prefers-reduced-motion: no-preference) and (min-height: 580px)");
const buttons = bays.map((bay, index) => {
  const button = document.createElement("button");
  const title = bay.querySelector("h3").textContent;
  button.innerHTML = `<span>${String(index + 1).padStart(2, "0")}</span>
    <span></span><svg aria-hidden="true"><use href="#i-arrow-right" /></svg>`;
  button.children[1].textContent = title;
  button.setAttribute("aria-label", `${index + 1}. ${title}`);
  button.setAttribute("aria-controls", bay.id);
  button.addEventListener("click", () => {
    // Jump within the pinned interval; the drawer itself handles the transition.
    const start = scrollY + roadmap.getBoundingClientRect().top - header.clientHeight;
    const distance = roadmap.offsetHeight - stage.offsetHeight;
    window.scrollTo({ top: start + (distance * index) / (bays.length - 1), behavior: "instant" });
  });
  controls.append(button);
  return button;
});

let currentModule;
function updateRack() {
  if (!motion.matches) return;
  const bounds = roadmap.getBoundingClientRect();
  if (bounds.top > innerHeight || bounds.bottom < 0) return;
  const height = stage.offsetHeight;
  const offset = header.clientHeight - bounds.top;
  const progress = Math.max(0, Math.min(1, offset / (bounds.height - height)));
  const approach = Math.max(0, Math.min(1, -offset / height));
  stage.style.setProperty("--approach", approach);
  const next = approach > 0.46 ? -1 : Math.round(progress * (bays.length - 1));
  if (next === currentModule) return;
  currentModule = next;
  stage.style.setProperty("--slot", Math.max(0, next));
  bays.forEach((bay, index) => {
    bay.classList.toggle("extended", index === next);
    buttons[index].setAttribute("aria-pressed", String(index === next));
  });
}
function configureRack() {
  roadmap.classList.toggle("interactive", motion.matches);
  updateRack();
}
motion.addEventListener("change", configureRack);
window.addEventListener("scroll", updateRack, { passive: true });
window.addEventListener("resize", updateRack);
configureRack();
