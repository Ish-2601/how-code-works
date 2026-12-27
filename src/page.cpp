#include "page.h"
#include <cstdlib>
#include <emscripten.h>

// All the JavaScript is in this file.
EM_JS_DEPS(page, "$UTF8ToString,$stringToNewUTF8");

EM_JS(void, js_setHtml, (const char* id, const char* html), {
    const element = document.getElementById(UTF8ToString(id));
    if (!element) return console.error("Missing element: " + UTF8ToString(id));
    // aria-live boxes get read out on every change, so skip ones that didn't change
    const same = UTF8ToString(html);
    if (element.hasAttribute("aria-live") && element.lastHtml === same) return;
    element.lastHtml = same;
    // redrawing deletes the button you just pressed, so find its replacement
    const active = document.activeElement;
    const key = active && element.contains(active) && active.dataset.do ? active.dataset : null;
    // lamps that just came on get "just-on" so they pop
    const lights = () => [...element.querySelectorAll(".lamp, .bit, .bulb")];
    const isOn = (light) => light.classList.contains("on") || light.getAttribute("aria-pressed") === "true";
    const before = lights().map(isOn);
    element.innerHTML = same;
    const after = lights();
    if (after.length === before.length) after.forEach((light, i) => light.classList.toggle("just-on", isOn(light) && !before[i]));
    if (!key) return;
    const n = key.n ? "[data-n=\"" + key.n + "\"]" : "";
    const again = element.querySelector("[data-do=\"" + key.do + "\"]" + n);
    if (again) again.focus({ preventScroll: true });
    else globalThis.focusLost = true;  // catchFocus deals with this
});

EM_JS(void, js_set, (const char* id, const char* what, const char* value, int on), {
    const element = document.getElementById(UTF8ToString(id));
    if (!element) return console.error("Missing element: " + UTF8ToString(id));
    const kind = UTF8ToString(what);
    if (kind === "class") element.classList.toggle(UTF8ToString(value), !!on);
    else if (kind === "text") {
        const text = UTF8ToString(value);
        if (element.textContent !== text) element.textContent = text;  // or it gets read out twice
    }
    else if (kind === "label") element.setAttribute("aria-label", UTF8ToString(value));
    else if (kind === "value") element.value = UTF8ToString(value);
    else if (kind === "rows") element.rows = on;
    else if (kind === "pressed") element.setAttribute("aria-pressed", !!on);
    else {
        if (on && document.activeElement !== document.body && element.contains(document.activeElement)) globalThis.focusLost = true;
        element[kind] = !!on;
    }
});

EM_JS(void, js_listen, (), {
    // data-do="part.action" -> onAction
    document.addEventListener("click", (event) => {
        // data-pick-all: the first click selects everything
        const box = event.target;
        if ("pickAll" in box.dataset && box.value === box.defaultValue) box.select();
        const button = event.target.closest("[data-do]");
        if (!button || button.disabled) return;
        globalThis.focusLost = false;
        const name = stringToNewUTF8(button.dataset.do);
        _onAction(name, Number(button.dataset.n || 0), button.getAttribute("aria-pressed") === "true");
        _free(name);
    });
    document.addEventListener("keydown", (event) => {
        if (event.key !== "Enter" || event.isComposing) return;
        // ignore Enter being held down
        if (event.repeat) return event.target.closest("button") && event.preventDefault();
        // Enter in a text box presses the button in data-enter
        const next = event.target.dataset.enter;
        if (next) document.querySelector("[data-do=\"" + next + "\"]").click();
    });
    // data-input="part.name" -> onTyping
    document.addEventListener("input", (event) => {
        if (!event.target.dataset.input) return;
        const name = stringToNewUTF8(event.target.dataset.input);
        const value = stringToNewUTF8(event.target.value);
        _onTyping(name, value);
        _free(name);
        _free(value);
    });
});

EM_JS(void, js_showAll, (const char* id), {
    const element = document.getElementById(UTF8ToString(id));
    if (element) element.scrollIntoView({ block: "nearest" });
});

EM_JS(void, js_showAbove, (const char* id), {
    const element = document.getElementById(UTF8ToString(id));
    const bar = document.querySelector(".bar").offsetHeight;  // it covers the top of the page
    if (matchMedia("(max-width: 820px)").matches && element.getBoundingClientRect().top < bar) element.scrollIntoView();
});

EM_JS(int, js_lessMotion, (), { return matchMedia("(prefers-reduced-motion: reduce)").matches; });

// When things start to move, skip the finished ones (sparks, lights) to the end.
EM_JS(void, js_skipOldMotion, (), {
    for (const old of document.getAnimations()) if (old.effect.getTiming().iterations !== Infinity) old.finish();
});

EM_JS(void, js_announce, (const char* what), {
    const box = document.getElementById("announcer");
    const text = UTF8ToString(what);
    box.textContent = box.textContent === text ? text + "\u00a0" : text;  // so the same words twice still count as a change
});

EM_JS(void, js_catchFocus, (const char* id), {
    if (!globalThis.focusLost) return;
    globalThis.focusLost = false;
    const box = document.getElementById(UTF8ToString(id));
    let next = box.matches("button") ? box : box.querySelector("button:not(:disabled)");
    if (!next) {
        next = box;
        box.tabIndex = -1;
    }
    next.focus({ preventScroll: true });
    if (next.matches(":focus-visible")) next.scrollIntoView({ block: "nearest" });  // show keyboard users where they are
});

// localStorage throws if the browser blocks it
EM_JS(void, js_remember, (const char* name, const char* value), {
    try { localStorage.setItem("how-code-works." + UTF8ToString(name), UTF8ToString(value)); } catch (error) {}
});
EM_JS(char*, js_recall, (const char* name), {
    let value = null;
    try { value = localStorage.getItem("how-code-works." + UTF8ToString(name)); } catch (error) {}
    return stringToNewUTF8(value || "");
});
EM_JS(void, js_startAgain, (), {
    try {
        for (const name of Object.keys(localStorage)) if (name.startsWith("how-code-works.") && name !== "how-code-works.motion") localStorage.removeItem(name);
    } catch (error) {}
    globalThis.startingAgain = true;  // so js_keepPlace doesn't put them back
    history.scrollRestoration = "manual";  // open at the top
    location.replace(location.href.split("#")[0]);
});

// Browsers try to keep your place after a reload, but this page changes height while it loads
// so they get it wrong. This saves which box was near the top, and how far down it was.
EM_JS(void, js_keepPlace, (), {
    const boxes = [...document.querySelectorAll("main section, main .ask, main .text, main .stage, main .job, main details")];
    const size = (box) => box.getBoundingClientRect();
    let saved = null;
    try { saved = JSON.parse(sessionStorage.getItem("how-code-works.place")); } catch (error) {}
    const how = performance.getEntriesByType("navigation")[0];
    if (!how || how.type === "navigate") saved = null;  // came from a link, so start at the top or at the #part
    const linked = location.hash && document.getElementById(location.hash.slice(1));

    const goThere = () => {
        if (saved) {
            let [i, top] = saved;
            while (i > 0 && !size(boxes[i]).height) { i--; top = 60; }  // it's hidden for now, use the one before
            const start = size(boxes[i]).top;
            const next = boxes.slice(i + 1).map(size).find((box) => box.height && box.top > start);
            const room = (next ? next.top : size(document.body).bottom) - start;
            if (top < 120 - room) top = 60;  // it got shorter, so show all of it
            scrollBy({ top: start - top, behavior: "instant" });
        } else if (linked) linked.scrollIntoView({ behavior: "instant" });
    };
    goThere();
    // fonts and pictures can still change the height, so hold on until they're done or the reader does something
    const watch = new ResizeObserver(goThere);
    watch.observe(document.body);
    const stop = () => watch.disconnect();
    for (const what of ["wheel", "touchstart", "pointerdown", "keydown"]) addEventListener(what, stop, { once: true, passive: true });
    setTimeout(() => { stop(); history.scrollRestoration = "auto"; }, 3000);

    const save = () => {
        let i = 0;
        boxes.forEach((box, n) => { if (size(box).height && size(box).top < innerHeight / 3) i = n; });
        try {
            if (globalThis.startingAgain) return sessionStorage.removeItem("how-code-works.place");
            sessionStorage.setItem("how-code-works.place", JSON.stringify([i, size(boxes[i]).top]));
            history.scrollRestoration = "manual";  // for next time
        } catch (error) {}
    };
    addEventListener("pagehide", save);
    addEventListener("pageshow", (event) => { if (event.persisted) history.scrollRestoration = "auto"; });
});

EM_JS(void, js_moveFocus, (const char* id), {
    const button = document.getElementById(UTF8ToString(id));
    button.focus({ preventScroll: true });
    button.scrollIntoView({ block: "nearest" });
});

EM_JS(void, js_loadFonts, (), { document.getElementById("fonts").media = "all"; });

// C++ versions
void setHtml(const std::string& id, const std::string& html) { js_setHtml(id.c_str(), html.c_str()); }
void setText(const std::string& id, const std::string& text) { js_set(id.c_str(), "text", text.c_str(), 0); }
void setClass(const std::string& id, const std::string& name, bool on) { js_set(id.c_str(), "class", name.c_str(), on); }
void setValue(const std::string& id, const std::string& value) { js_set(id.c_str(), "value", value.c_str(), 0); }
void setRows(const std::string& id, int rows) { js_set(id.c_str(), "rows", "", rows); }
void setHidden(const std::string& id, bool hidden) { js_set(id.c_str(), "hidden", "", hidden); }
void setDisabled(const std::string& id, bool disabled) { js_set(id.c_str(), "disabled", "", disabled); }
void setPressed(const std::string& id, bool pressed) { js_set(id.c_str(), "pressed", "", pressed); }
void setLabel(const std::string& id, const std::string& label) { js_set(id.c_str(), "label", label.c_str(), 0); }
void announce(const std::string& text) { js_announce(text.c_str()); }
void catchFocus(const std::string& id) { js_catchFocus(id.c_str()); }
void moveFocus(const std::string& id) { js_moveFocus(id.c_str()); }
void keepPlace() { js_keepPlace(); }
void showAll(const std::string& id) { js_showAll(id.c_str()); }
void showAbove(const std::string& id) { js_showAbove(id.c_str()); }
void startListening() {
    js_listen();
    js_loadFonts();
}

// nothing animates unless the page has the class "moving"
static bool still = true;
bool lessMotion() { return still; }
void setLessMotion(bool yes) {
    still = yes;
    setClass("page", "moving", !still);
    if (!still) js_skipOldMotion();
}
bool computerWantsLessMotion() { return js_lessMotion(); }

void remember(const std::string& name, const std::string& value) { js_remember(name.c_str(), value.c_str()); }
std::string recall(const std::string& name) {
    char* value = js_recall(name.c_str());
    std::string copy = value;
    std::free(value);
    return copy;
}
void startAgain() { js_startAgain(); }

std::string escapeHtml(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}
