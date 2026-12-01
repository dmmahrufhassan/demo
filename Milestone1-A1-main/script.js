"use strict";

const menuToggle = document.querySelector(".menu-toggle");
const siteNav = document.querySelector("#site-nav");
const ticketSection = document.querySelector("#tickets");
const ticketFeedback = document.querySelector("#ticket-feedback");

function closeMenu() {
  if (!menuToggle || !siteNav) return;
  menuToggle.setAttribute("aria-expanded", "false");
  siteNav.classList.remove("is-open");
}

menuToggle?.addEventListener("click", () => {
  const isOpen = menuToggle.getAttribute("aria-expanded") === "true";
  menuToggle.setAttribute("aria-expanded", String(!isOpen));
  siteNav?.classList.toggle("is-open", !isOpen);
});

siteNav?.querySelectorAll("a").forEach((link) => {
  link.addEventListener("click", closeMenu);
});

document.querySelectorAll(".register-button").forEach((button) => {
  button.addEventListener("click", () => {
    ticketSection?.scrollIntoView({ behavior: "smooth", block: "start" });
    ticketSection?.querySelector(".ch-size")?.focus({ preventScroll: true });
  });
});

document.querySelectorAll(".ticket-button").forEach((button) => {
  button.addEventListener("click", () => {
    const plan = button.dataset.plan;
    document.querySelectorAll(".ticket-card-selected").forEach((card) => {
      card.classList.remove("ticket-card-selected");
    });
    button.closest(".ch-shape, .bg-colorpro")?.classList.add("ticket-card-selected");

    if (ticketFeedback && plan) {
      ticketFeedback.textContent = plan === "Team"
        ? "Team plan selected. Contact details are not connected to this demo yet."
        : `${plan} pass selected. Registration is not connected to this demo yet.`;
    }
  });
});
