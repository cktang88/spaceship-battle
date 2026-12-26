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
assert.equal(get("bill").textContent, measured.debit.toFixed(2)+" PJ");
assert.equal(get("hot").textContent, measured.installed_heat.toFixed(2)+" TJ");
const model=JSON.parse(get("data").textContent);
assert.equal(model.points.length,15);
assert.equal(model.dispatch.length,5);
assert.ok(Math.abs(Math.max(...model.points.map(pair=>pair[1]))-measured.peak)<1e-6);
for(const [i,[status,cycle,transport,rate]] of model.dispatch.entries()){
    get("pad").value=i;get("pad").input();
    const F=measured.gross+cycle+transport, B=measured.regen+cycle;
    const charge=F/.9965-B*.9965;
    const heat=(charge-F+B)*1000+measured.cover;
    assert.equal(get("bill").textContent,charge.toFixed(2)+" PJ");
    assert.equal(get("hot").textContent,heat.toFixed(2)+" TJ");
    assert.equal(get("padO").textContent,status);
    assert.ok(get("turnPlot").innerHTML.includes(rate.toFixed(3)+" PW"));
    assert.equal(get("powerVerdict").fail,false);
}
get("pad").value=0;get("pad").input();
assert.equal(get("wet").textContent, "0.0399 g");
assert.equal(get("rim").textContent, "171 m");
const checks = [
    ["heatVerdict", [true, false, false, false]],
    ["powerVerdict", [false, true, true, false, true]],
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

