#include "browserview.h"

#include "common/script/jsstring.h"

std::string BrowserView::styleScript(std::string_view styleId, std::string_view css)
{
    std::string script = "(function () {\n";
    script += "  const id = " + jsstring::quote(styleId) + ";\n";
    script += "  const css = " + jsstring::quote(css) + ";\n";
    script += R"JS(
  const root = document.documentElement;
  if (!root) return;
  let style = document.getElementById(id);
  if (!style) {
    style = document.createElement("style");
    style.id = id;
    root.appendChild(style);
  }
  if (style.textContent !== css) style.textContent = css;
})();
)JS";
    return script;
}

std::string BrowserView::collectClassesAndIdsScript()
{
    return R"JS(
(function () {
  const classes = new Set();
  const ids = new Set();
  const nodes = document.querySelectorAll("[class],[id]");
  for (let i = 0; i < nodes.length && i < 20000; ++i) {
    const node = nodes[i];
    if (node.id) ids.add(node.id);
    if (node.classList) for (const name of node.classList) classes.add(name);
  }
  return [Array.from(classes).slice(0, 5000).join("\n"), Array.from(ids).slice(0, 5000).join("\n")];
})();
)JS";
}

bool BrowserView::recordVisit(HistoryStore& history, std::string_view url, std::string_view title, long long now,
                              bool privateWindow)
{
    return !privateWindow && history.add(url, title, now);
}

bool BrowserView::recordTitle(HistoryStore& history, std::string_view url, std::string_view title, bool privateWindow)
{
    return !privateWindow && history.setTitle(url, title);
}
