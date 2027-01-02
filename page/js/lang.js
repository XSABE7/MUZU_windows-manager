(function () {
  "use strict";
  var root = document.documentElement;

  function applyLang(lang) {
    var next = lang === "th" ? "th" : "en";
    root.setAttribute("data-lang", next);
    root.setAttribute("lang", next);
    document.title = next === "th"
      ? "MUZUwm LTS 5.20 — เอกสาร"
      : "MUZUwm LTS 5.20";
    var btns = document.querySelectorAll(".lang-btn");
    for (var i = 0; i < btns.length; i++) {
      var active = btns[i].getAttribute("data-set-lang") === next;
      btns[i].setAttribute("aria-pressed", active ? "true" : "false");
    }
    try {
      localStorage.setItem("muzuwm_doc_lang", next);
    } catch (e) {}
  }

  function initLang() {
    var saved = "en";
    try {
      saved = localStorage.getItem("muzuwm_doc_lang") || "en";
    } catch (e) {}
    applyLang(saved);

    var btns = document.querySelectorAll(".lang-btn");
    for (var i = 0; i < btns.length; i++) {
      btns[i].addEventListener("click", function () {
        applyLang(this.getAttribute("data-set-lang"));
      });
    }
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initLang);
  } else {
    initLang();
  }
})();
