(function () {
  "use strict";

  function el(tag, attrs, children) {
    var node = document.createElement(tag);
    if (attrs) {
      Object.keys(attrs).forEach(function (k) {
        if (k === "className") {
          node.className = attrs[k];
        } else if (k === "textContent") {
          node.textContent = attrs[k];
        } else {
          node.setAttribute(k, attrs[k]);
        }
      });
    }
    if (children) {
      children.forEach(function (ch) {
        if (ch) node.appendChild(ch);
      });
    }
    return node;
  }

  function renderFeatures(container, items) {
    if (!container || !items) return;
    items.forEach(function (item) {
      container.appendChild(
        el("div", { className: "feature" }, [
          el("h2", null, [
            el("span", { className: "lang-en", textContent: item.title.en }),
            el("span", { className: "lang-th", textContent: item.title.th })
          ]),
          el("p", { className: "lang-en", textContent: item.body.en }),
          el("p", { className: "lang-th", textContent: item.body.th })
        ])
      );
    });
  }

  function buildTable(headers, rows, langClass) {
    var headCells = headers.map(function (h) {
      return el("th", { textContent: h });
    });
    var bodyRows = rows.map(function (row) {
      return el("tr", null, row.map(function (cell, idx) {
        var td = el("td");
        if (idx === 0) {
          td.appendChild(el("strong", { textContent: cell }));
        } else {
          td.textContent = cell;
        }
        return td;
      }));
    });
    return el("div", { className: "table-wrap " + langClass }, [
      el("table", null, [
        el("thead", null, [el("tr", null, headCells)]),
        el("tbody", null, bodyRows)
      ])
    ]);
  }

  function renderBilingualTable(container, data) {
    if (!container || !data) return;
    container.appendChild(buildTable(data.headers.en, data.rows.en, "lang-en"));
    container.appendChild(buildTable(data.headers.th, data.rows.th, "lang-th"));
  }

  function renderRoadmap(container, roadmap) {
    if (!container || !roadmap) return;
    ["en", "th"].forEach(function (lang) {
      var list = el("ul", { className: "lang-" + lang });
      roadmap[lang].forEach(function (entry) {
        var li = el("li");
        li.appendChild(el("strong", { textContent: entry.version + ": " }));
        li.appendChild(document.createTextNode(entry.desc));
        list.appendChild(li);
      });
      container.appendChild(list);
    });
  }

  function initRender() {
    var d = window.MUZU_DOCS;
    if (!d) return;
    renderFeatures(document.getElementById("mount-features"), d.features);
    renderBilingualTable(document.getElementById("mount-comparison"), d.comparison);
    renderBilingualTable(document.getElementById("mount-keybindings"), d.keybindings);
    renderBilingualTable(document.getElementById("mount-configs"), d.configs);
    renderBilingualTable(document.getElementById("mount-ipc"), d.ipc);
    renderBilingualTable(document.getElementById("mount-architecture"), d.architecture);
    renderRoadmap(document.getElementById("mount-roadmap"), d.roadmap);
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initRender);
  } else {
    initRender();
  }
})();
