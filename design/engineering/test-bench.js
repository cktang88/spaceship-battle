// Optional Node.js smoke test. Exercises all controls with the embedded measurements.
// This verifies numeric behavior and finite SVG coordinates, not browser layout.
const fs = require("node:fs");
const vm = require("node:vm");
const assert = require("node:assert/strict");
const html = fs.readFileSync(__dirname + "/Bench.html", "utf8");
const ui = new Map(), presets = [];
function element(attrs) {
    const e = {
        classList: { toggle: (key, value) => {e[key] = value;} },
        addEventListener: (event, fun) => {e[event] = fun;},
        dataset: {}
    };
    for (const m of attrs.matchAll(/([\w-]+)="([^"]*)"/g)) e[m[1]] = m[2];
    if (e.id) {
        assert(!ui.has(e.id), "Duplicate element " + e.id);
        ui.set(e.id, e);
    }
    if (e["data-set"]) {
        e.dataset.set = e["data-set"];
        presets.push(e);
    }
}
for (const m of html.matchAll(/<\w+\s+([^>]+)>/g)) element(m[1]);
const get = id => ui.get(id);
get("data").textContent = html.match(/<script id="data"[^>]*>(.+?)<\/script>/s)[1];
const inputs = [...ui.values()].filter(e=>e.type==="range" || e.type==="checkbox");
const document = {
    getElementById: get,
    querySelectorAll: selector => selector === "input" ? inputs : presets
};
const source = html.match(/<script>\s*(.+?)<\/script>/s)[1];
vm.runInNewContext(source, {document});
function outputsValid() {
    for(const [id, el] of ui) {
        const value = (el.innerHTML || "") + (el.textContent || "");
        assert(!/NaN|Infinity|undefined/.test(value), "Bad number in " + id);
        if(id.endsWith("Plot"))assert(value.includes("<"),"Empty plot " + id);
    }
}
outputsValid();
const measured = JSON.parse(get("data").textContent).m;
assert(!html.includes("@@"),"Unfilled exhibit field");
assert.equal(get("shadowPlot").innerHTML.includes(measured.sep.toFixed(2)+"°"),true);
assert.equal(html.includes(measured.dark.toLocaleString("en-US",{maximumFractionDigits:0})+" km"),true);
assert.equal(html.includes(measured.shadow_time.toFixed(2)+" hours"),true);
assert.match(get("heatVerdict").textContent, /185\.12/);
assert.equal(get("bill").textContent, "17.22 PJ");
assert.equal(get("hot").textContent, "84.63 TJ");
assert.equal(get("wet").textContent, "0.0399 g");
assert.equal(get("rim").textContent, "171 m");
const checks = [
    ["heatVerdict", [true, false, false, false]],
    ["powerVerdict", [false, true, true]],
    ["gateVerdict", [false, true, true, true]],
    ["refitVerdict", [false, true, false, true]]
];
let i=0;
for (const [id, states] of checks) for(const fail of states) {
    const click = presets[i++];
    click.click();
    outputsValid();
    assert.equal(get(id).fail,fail,click.dataset.set);
}
assert.equal(i,presets.length);
for (const e of inputs) {
    for (let k=0;k<2;k++) {
        if(e.type==="checkbox") e.checked=!!k;
        else e.value=k?e.max:e.min;
        e.input();
        outputsValid();
    }
}
console.log(i+" presets, "+inputs.length+" controls and all chart coordinates checked.");

