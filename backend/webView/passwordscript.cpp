#include "passwordscript.h"

#include "common/script/jsstring.h"

namespace passwordscript {

namespace {

// The user name field of a password field: the last filled text, email or tel field before it, in
// its form (or the page, without a form).
constexpr std::string_view kFindFields = R"JS(
  function visible(el) { return !!(el.offsetWidth || el.offsetHeight || el.getClientRects().length); }
  function passwordField(root) {
    const all = Array.from(root.querySelectorAll('input[type="password"]'));
    return all.find(visible) || all[0] || null;
  }
  function usernameField(password) {
    const root = password.form || document;
    const inputs = Array.from(root.querySelectorAll('input'));
    const before = inputs.slice(0, inputs.indexOf(password)).filter(function (el) {
      const type = (el.type || 'text').toLowerCase();
      return (type === 'text' || type === 'email' || type === 'tel') && visible(el);
    });
    return before.length ? before[before.length - 1] : null;
  }
)JS";

} // namespace

std::string capture(std::string_view token)
{
    std::string script = "(function () {\n  if (window.__liteWebPasswords) return;\n  window.__liteWebPasswords = true;\n";
    script += "  const token = " + jsstring::quote(token) + ";\n";
    script += kFindFields;
    script += R"JS(
  let last = '';
  function report(root) {
    const password = passwordField(root);
    if (!password || !password.value) return;
    const user = usernameField(password);
    const message = JSON.stringify({ username: user ? user.value : '', password: password.value });
    if (message === last) return;
    last = message;
    console.log(token + message);
  }
  document.addEventListener('submit', function (event) { report(event.target); }, true);
  document.addEventListener('click', function (event) {
    const button = event.target.closest && event.target.closest('button, input[type="submit"], input[type="image"], [role="button"]');
    if (!button) return;
    const form = button.form || button.closest('form');
    report(form || document);
  }, true);
  document.addEventListener('keydown', function (event) {
    if (event.key !== 'Enter' || !event.target || event.target.tagName !== 'INPUT') return;
    report(event.target.form || document);
  }, true);
})();
)JS";
    return script;
}

std::string captureFor(bool offerPasswords, bool privateWindow, const std::function<bool()>& keyringAvailable,
                       std::string_view token)
{
    if (!offerPasswords || privateWindow || !keyringAvailable()) return {};
    return capture(token);
}

std::string fill(std::string_view username, std::string_view password)
{
    std::string script = "(function () {\n";
    script += "  const username = " + jsstring::quote(username) + ";\n";
    script += "  const secret = " + jsstring::quote(password) + ";\n";
    script += kFindFields;
    script += R"JS(
  function set(el, value) {
    const setter = Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, 'value').set;
    setter.call(el, value);
    el.dispatchEvent(new Event('input', { bubbles: true }));
    el.dispatchEvent(new Event('change', { bubbles: true }));
  }
  const password = passwordField(document);
  if (!password || password.value) return false;
  const user = usernameField(password);
  if (user && !user.value && username) set(user, username);
  set(password, secret);
  return true;
})();
)JS";
    return script;
}

} // namespace passwordscript
