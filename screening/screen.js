"use strict";
(() => {
  const $ = id => document.getElementById(id);
  const pack = JSON.parse($("pack").textContent);
  const {fps, count, duration, chapters, shots, records, links, files, clips} = pack;
  const clamp = f => Math.min(count-1, Math.max(0, Math.floor(f)));
  const pad = n => String(n).padStart(2, "0");
  const time = (f, detail=false) => pad(Math.floor(f/(60*fps))) + ":" +
    pad(Math.floor(f/fps)%60) + (detail ? ":"+pad(f%fps) : "");
  const active = (items, f) => {
    let n = items.length - 1;
    while (n >= 0 && items[n].start > f) --n;
    return n;
  };
  const svg = icon => '<svg aria-hidden="true"><use href="#i-' + icon + '"/></svg>';
  const label = (btn, s) => {
    btn.setAttribute("aria-label", s);
    btn.title = s;
  };
  const press = (btn, on) => btn.setAttribute("aria-pressed", on);
  const announce = s => { $("announce").textContent = s; };
  const lower = n => (n?.tagName || "").toLowerCase();

  const editions = {
    print: {name:"Film", detail:"24 fps   ·   Stereo   ·   Port records in picture"},
    neutral: {name:"Neutral", detail:"24 fps   ·   Stereo   ·   Ungraded"},
    layout: {name:"Layout", detail:"8 fps   ·   Silent   ·   Camera study"}
  };
  const index = {chapters, shots, records};
  const page = document.documentElement, panel = $("panel");
  const lane = $("lane"), scrub = $("scrub");
  const chosen = {};
  // The finished film has one clock and two possible encodes. Resolve
  // the actual file on playback, since a local page cannot list siblings.
  let filmSource = null;
  let film = $("film"), which = "print", frame = 0;
  let mounted = false, resume = false, detail = false, subtitles = false;
  let held = false, rolling = false, pending = null, timer, fadeTimer;
  let chapterIndex = -1, recordIndex = -2, currentTab = "chapters";
  let muted = false, volume = 1, finished = false;
  let ran = false;

  function blocked() { return !$("failure").hidden; }
  function playing() { return mounted && !film.paused && !film.ended; }
  function compareStep() { return which === "layout" ? 3 : 1; }
  function syncTime() {
    $("time").textContent = time(frame, detail);
    $("duration").textContent = detail ? time(count, true) : duration;
    label($("clock"), time(frame, detail) + " of " + $("duration").textContent +
      (detail ? ". Hide frames" : ". Show frames"));
    scrub.setAttribute("aria-valuetext", time(frame, true));
  }
  function cameraLink() {
    const shot = shots[active(shots, frame)];
    return links.blocking + "#" + shot.slug + ":" + (frame-shot.start);
  }
  function writeRecords() {
    let idx = active(records, frame);
    if (idx >= 0 && frame >= records[idx].end) idx = -1;
    if (!mounted || blocked() || !film.readyState || pending !== null) idx = -1;
    if (idx === recordIndex) return;
    recordIndex = idx;
    const words = idx < 0 ? "" : records[idx].lines.join("\n");
    const show = which === "neutral" && subtitles;
    $("subs").hidden = !show || !words;
    $("subs").textContent = show ? words : "";
    // Print lettering is already on the film. Its digital equivalent is
    // exposed only to screen readers. No second visible print overlay.
    $("speech").textContent = which === "print" || show ? words : "";
  }
  function position(f, atEnd=false) {
    frame = clamp(f);
    finished = atEnd;
    scrub.value = frame;
    lane.style.setProperty("--pos", (frame*100/(count-1)).toFixed(4) + "%");
    syncTime();
    const n = active(chapters, frame);
    if (n !== chapterIndex) {
      chapterIndex = n;
      $("chapter").dataset.index = pad(n+1);
      $("chapter").firstElementChild.textContent = chapters[n].name;
      label($("chapter"), "Chapter " + (n+1) + " · " + chapters[n].name + " (C)");
    }
    $("inspect").href = cameraLink();
    writeRecords();
  }
  function refreshCC() {
    $("house").classList.toggle("readable", mounted && !blocked() &&
      (which === "print" || (which === "neutral" && subtitles)));
    $("cc").hidden = which !== "neutral";
    press($("cc"), subtitles);
    const text = (subtitles ? "Hide" : "Show") + " port records (V)";
    label($("cc"), text);
    const extra = which === "neutral" ? (subtitles ? "   ·   Port records on" : "   ·   Port records off") : "";
    $("details").textContent = editions[which].detail + extra;
    recordIndex = -2;
    writeRecords();
  }
  function switchCC() {
    if (which !== "neutral") { announce("Port records can be toggled on Neutral."); return; }
    subtitles = !subtitles;
    refreshCC();
    announce(subtitles ? "Showing port records" : "Port records off");
  }
  function quiet() {
    clearTimeout(fadeTimer);
    page.classList.remove("quiet");
    if (page.classList.contains("theatre") && playing() && !held && !panel.open)
      fadeTimer = setTimeout(() => {
        if (playing() && !held && !panel.open) page.classList.add("quiet");
      }, 2100);
  }
  function playButton() {
    const icon = finished ? "replay" : playing() ? "pause" : "play";
    $("play").innerHTML = svg(icon);
    label($("play"), icon[0].toUpperCase() + icon.slice(1) + " (K)");
    quiet();
  }
  function setLevel() {
    const silent = which === "layout";
    film.muted = muted || silent;
    film.volume = volume;
    const mute = !volume || muted;
    $("level").disabled = $("sound").disabled = silent;
    $("level").value = silent || mute ? 0 : Math.round(volume*100);
    $("level").style.setProperty("--gain", $("level").value + "%");
    $("sound").innerHTML = svg(silent || mute ? "mute" : "sound");
    label($("sound"), silent ? "Layout is silent" : (mute ? "Unmute" : "Mute") + " (M)");
  }
  function toggleMute() {
    if (which === "layout") return;
    if (!volume) { volume = 0.6; muted = false; }
    else muted = !muted;
    setLevel();
  }
  function fileKey() { return which === "print" ? filmSource || "review" : which; }
  function sourceInfo() {
    if (which === "print") {
      const name = {print:"Print", review:"Review"}[filmSource] || "Film";
      editions.print.name = name;
      $("print").textContent = name;
      $("print").title = filmSource ? files[filmSource] + " · Full film (1)" :
        "Full film · Print if available, otherwise Review (1)";
      editions.print.detail = film.videoWidth && filmSource ?
        name + "   ·   " + film.videoWidth + " × " + film.videoHeight + "   ·   24 fps   ·   Stereo" :
        "24 fps   ·   Stereo   ·   Port records in picture";
    }
    film.setAttribute("aria-label", "TARE · " + editions[which].name);
    $("direct").href = chosen[which] || files[fileKey()];
    $("direct").title = "Open " + files[fileKey()];
    refreshCC();
  }
  function edition() {
    for (const key of Object.keys(editions)) press($(key), key === which);
    $("start").lastElementChild.textContent =
      {print:"Play film", neutral:"Play neutral", layout:"Play layout"}[which];
    setLevel();
    sourceInfo();
    playButton();
  }
  function fail(msg) {
    clearTimeout(timer);
    pending = null;
    $("cover").hidden = $("loading").hidden = true;
    $("failure").hidden = false;
    $("trouble").textContent = msg;
    $("house").classList.remove("readable");
    writeRecords();
    playButton();
  }
  function unavailable() {
    if (which === "neutral") {
      fail("Neutral needs the optional " + files.neutral + " master. Choose it here or return to the film.");
      return;
    }
    const name = which === "print" ? files.review + " or " + files.print : files[which];
    fail("Keep " + name + " beside Screening.html or choose it here.");
  }
  function loading() {
    clearTimeout(timer);
    timer = setTimeout(() => {
      if (!blocked() && (!film.readyState || film.seeking || (playing() && film.readyState < 3)))
        $("loading").hidden = false;
    }, 550);
  }
  function ready() {
    clearTimeout(timer);
    $("loading").hidden = true;
    writeRecords();
  }
  function accept(media) {
    if (media !== film || media.paused || media.seeking || held || pending !== null || media.ended) return false;
    return true;
  }
  function follow(media) {
    if (!media.requestVideoFrameCallback) return;
    // Use the timestamp of the picture sent to the compositor. The audio
    // clock can reach the following frame while the current one is visible.
    const tick = (_now, info) => {
      if (media !== film) return;
      if (accept(media)) position(Math.round(info.mediaTime * fps));
      media.requestVideoFrameCallback(tick);
    };
    media.requestVideoFrameCallback(tick);
  }
  function seek(target) {
    pending = clamp(target);
    position(pending);
    if (!film.readyState) return;
    // Seek 1/4 film frame inside the selected exposure. At 8 fps a single
    // layout picture spans three film frames. Keep the exact film selection
    // through a paused visit to Layout, including its remainder modulo three.
    film.currentTime = (pending + .25) / fps;
  }
  function run() {
    if (!mounted || blocked()) { mount(frame, true); return; }
    if (finished || film.ended) seek(0);
    const media = film;
    media.play().catch(error => {
      if (media !== film || error.name === "AbortError") return;
      if (error.name === "NotAllowedError") {
        announce("Press Play to resume.");
        playButton();
      } else unavailable();
    });
  }
  function mount(target, playNow) {
    const old = film, media = document.createElement("video");
    media.id = "film";
    media.playsInline = true;
    media.preload = "auto";
    film = media;
    ran = false;
    mounted = true;
    old.pause();
    old.replaceWith(media);
    old.removeAttribute("src");
    old.replaceChildren();
    old.load();
    $("failure").hidden = $("cover").hidden = true;
    pending = clamp(target);
    position(pending);
    edition();
    // Ignore a late seek, error or play event from the previous decoder.
    const on = (type, fn) => media.addEventListener(type, event => {
      if (media === film) fn(event);
    });
    const noEmbeddedText = () => {
      for (const track of media.textTracks)
        if (["captions", "subtitles"].includes(track.kind) && track.mode !== "disabled")
          track.mode = "disabled";
    };
    media.textTracks.addEventListener("addtrack", noEmbeddedText);
    media.textTracks.addEventListener("change", noEmbeddedText);
    on("loadedmetadata", () => {
      noEmbeddedText();
      if (which === "print") {
        if (!chosen.print)
          filmSource = media.currentSrc.endsWith("/" + files.review) ? "review" : "print";
        sourceInfo();
        announce(editions.print.name + " · " + files[fileKey()] + " · " + duration);
      }
      if (!Number.isFinite(media.duration) || Math.abs(media.duration * fps - count) > 1) {
        media.pause();
        fail("The selected file has a different running time. Choose the " + duration + " edition of " + files[fileKey()] + ".");
        return;
      }
      // The labelled camera study and both theatrical editions run 06:24.
      // The former has an extended frame with a shot slate underneath.
      if (media.videoWidth && media.videoHeight &&
          (media.videoWidth / media.videoHeight < 2.2) !== (which === "layout")) {
        media.pause();
        fail("This picture has a different frame shape. Choose " + files[fileKey()] + ".");
        return;
      }
      if (pending) seek(pending);
      else pending = null;
    });
    on("loadeddata", ready);
    on("seeked", () => {
      if (pending !== null && !media.seeking &&
          (!media.paused || Math.abs(media.currentTime*fps - pending - .25) < .6)) {
        const f = pending;
        pending = null;
        position(f);
      }
      ready();
    });
    on("seeking", loading);
    on("waiting", loading);
    on("playing", () => { ran = true; ready(); });
    on("play", playButton);
    on("pause", () => {
      // A slow decoder may have dropped pictures since its last compositor
      // callback. Settle on the image at the actual pause point. Leave an
      // explicit step or seek untouched, including the layout remainder.
      if (ran && !held && pending === null && !blocked() &&
          !media.ended && !media.seeking && media.readyState) {
        const f = clamp(Math.floor((media.currentTime*fps + .0001)/compareStep())*compareStep());
        if (frame !== f) seek(f);
      }
      ran = false;
      playButton();
    });
    on("error", unavailable);
    on("ended", () => { position(count-1, true); playButton(); });
    on("click", () => {
      if (page.classList.contains("quiet") && matchMedia("(pointer:coarse)").matches) quiet();
      else toggle();
    });
    if (!media.requestVideoFrameCallback)
      on("timeupdate", () => {
        if (accept(media)) position(Math.floor(media.currentTime * fps / compareStep())*compareStep());
      });
    loading();
    if (which === "print" && !chosen.print && !filmSource) {
      // Let the browser try the two local sources on one decoder. This
      // preserves the originating play gesture and the requested seek.
      for (const name of ["print", "review"]) {
        const source = document.createElement("source");
        source.src = files[name];
        if (name === "review") source.onerror = () => {
          if (media === film) unavailable();
        };
        media.append(source);
      }
    } else media.src = chosen[which] || files[fileKey()];
    // Give the new file a start position before the first play request.
    // The metadata handler repeats the seek on browsers that ignore it.
    if (pending) {
      try { media.currentTime = (pending + .25) / fps; } catch { /* Wait for metadata. */ }
    }
    follow(media);
    if (playNow) run();
  }
  function toggle() {
    if (playing()) film.pause();
    else run();
  }
  function compare(next) {
    if (next === which) return;
    const go = playing();
    which = next;
    if (mounted) mount(frame, go);
    else edition();
    announce(editions[which].name + " · " + time(frame, true));
  }
  function jump(target, playNow=false) {
    if (!mounted || blocked()) { mount(target, playNow); return; }
    if (!playNow) film.pause();
    seek(target);
    if (playNow && !playing()) run();
    playButton();
  }
  function step(sign) {
    const unit = compareStep();
    jump(Math.floor(frame/unit)*unit + sign*unit);
  }
  function cut(sign) {
    const i = Math.max(0, Math.min(shots.length-1, active(shots, frame) + sign));
    if (i !== active(shots, frame) || sign < 0) jump(shots[i].start, playing());
  }
  function preview(f) {
    const box = $("preview");
    box.hidden = false;
    box.innerHTML = "<span></span>";
    box.firstElementChild.textContent = time(f, true);
    box.append(shots[active(shots, f)].name);
    const left = f/(count-1) * lane.clientWidth - box.offsetWidth/2;
    box.style.left = Math.max(0, Math.min(lane.clientWidth-box.offsetWidth, left)) + "px";
  }
  function release() {
    if (!held) return;
    held = false;
    $("preview").hidden = true;
    if (rolling) run();
    quiet();
  }
  function options(tab) {
    currentTab = tab;
    const rows = $("rows");
    const items = index[tab], n = active(items, frame);
    for (const item in index) press($(item), item === tab);
    rows.replaceChildren();
    const out = document.createDocumentFragment();
    let here;
    items.forEach((entry, i) => {
      const b = document.createElement("button");
      b.innerHTML = "<b></b><span></span><time></time>";
      const [number, main, clock] = b.children;
      number.textContent = entry.slug || pad(i+1);
      clock.textContent = time(entry.start, !!entry.lines);
      if (entry.lines) {
        const [head, ...rest] = entry.lines;
        if (rest.length) {
          const small = document.createElement("small");
          small.textContent = head;
          main.append(small);
          main.append(rest.join(" "));
        } else main.textContent = head;
      } else {
        main.textContent = entry.name;
        if (entry.move) {
          const small = document.createElement("small");
          small.textContent = entry.move;
          main.append(small);
        }
      }
      if (n === i) {
        here = b;
        if (!entry.end || frame < entry.end) b.setAttribute("aria-current", "true");
      }
      b.onclick = () => {
        const go = resume || !mounted;
        resume = false;
        panel.close();
        // The first exposure of a printed record is nearly transparent.
        // A paused inspection should land at the end of its fade-in.
        jump(!go && which === "print" && entry.lines ? entry.legible : entry.start, go);
      };
      out.appendChild(b);
    });
    rows.append(out);
    rows.scrollTop = here ? here.offsetTop - rows.offsetTop - Math.max(0, rows.clientHeight/2 - 28) : 0;
  }
  function browse(section) {
    if (panel.open) return;
    resume = playing();
    film.pause();
    clearTimeout(fadeTimer);
    page.classList.remove("quiet");
    $("panelName").textContent = {index:"Film index", desks:"Studies and files", guide:"Keyboard", shorts:"Clips"}[section];
    panel.classList.toggle("wide", section === "shorts");
    $("shorts").hidden = section !== "shorts";
    $("tabs").hidden = $("rows").hidden = section !== "index";
    $("desks").hidden = section !== "desks";
    $("guide").hidden = section !== "guide";
    $("links").firstElementChild.href = cameraLink();
    $("links").firstElementChild.querySelector("span").textContent =
      "Camera blocking · " + shots[active(shots, frame)].slug + "   /   " + time(frame, true);
    panel.showModal();
    if (section === "index") options(currentTab);
    else if (section === "shorts") showClip(0, false);
    else $(section).scrollTop = 0;
    $("close").focus();
  }
  function link(place, url, name, icon, save=false) {
    const a = document.createElement("a");
    a.href = url;
    a.target = "_blank";
    a.rel = "noopener";
    if (save) a.download = url;
    a.innerHTML = "<span></span>" + svg(icon);
    a.firstElementChild.textContent = name;
    $(place).append(a);
  }
  // Excerpts own a separate decoder and clock. A clip can play even when
  // none of the full-length MP4s have been placed next to this page yet.
  let excerpt = null, clipIndex = 0;
  function stopClip() {
    if (!excerpt) return;
    const old = excerpt;
    excerpt = null;
    old.pause();
    // Drop the last painted frame before the dialog is used for another
    // clip. Some decoders retain currentSrc after src has been removed.
    const blank = document.createElement("video");
    blank.id = "clip";
    old.replaceWith(blank);
    old.removeAttribute("src");
    old.load();
    $("clipSpeech").textContent = "";
  }
  function showClip(n, playNow) {
    stopClip();
    clipIndex = n;
    const item = clips[n], media = document.createElement("video");
    const src = chosen[item.file] || item.file;
    excerpt = media;
    media.id = "clip";
    media.playsInline = media.controls = true;
    media.preload = "metadata";
    media.muted = muted;
    media.volume = volume;
    media.setAttribute("aria-label", "TARE · " + item.name);
    $("clipLink").href = src;
    $("clipError").hidden = true;
    $("clip").replaceWith(media);
    for (const [i, btn] of Array.from($("selection").children).entries()) press(btn, n === i);
    const error = msg => {
      if (media !== excerpt) return;
      media.pause();
      media.hidden = true;
      $("clipError").hidden = false;
      $("clipMessage").textContent = msg;
    };
    media.onerror = () => error("Keep " + item.file + " beside Screening.html or choose it here.");
    media.onloadedmetadata = () => {
      if (Math.abs(media.duration * fps - item.frames) > 1)
        error("Choose the " + item.duration + " clip " + item.file + ".");
    };
    media.ontimeupdate = () => {
      if (media !== excerpt || media.hidden) return;
      const f = item.start + Math.floor(media.currentTime * fps);
      const cue = records[active(records, f)];
      const words = cue && f < cue.end && !media.ended ? cue.lines.join("\n") : "";
      if ($("clipSpeech").textContent !== words) $("clipSpeech").textContent = words;
    };
    media.src = src;
    if (playNow) media.play().catch(e => {
      if (e.name === "NotSupportedError") media.onerror();
    });
  }
  function theatre(show) {
    page.classList.toggle("theatre", show);
    $("full").innerHTML = svg(show ? "exit" : "full");
    label($("full"), (show ? "Exit full screen" : "Full screen") + " (F)");
    quiet();
  }
  async function full() {
    const expand = !page.classList.contains("theatre");
    theatre(expand);
    try {
      if (expand && document.fullscreenEnabled) await page.requestFullscreen();
      if (!expand && document.fullscreenElement) await document.exitFullscreen();
    } catch {
      // Browsers without permission still get a clean view within the window.
    }
  }
  function keys(e) {
    if (panel.open || e.altKey || e.metaKey || e.ctrlKey || e.defaultPrevented) return;
    const tag = lower(e.target), k = e.key.toLowerCase();
    if (tag === "input" && ["arrowleft","arrowright","home","end","pageup","pagedown"].includes(k)) return;
    if (k === " " && ["button","a"].includes(tag)) return;
    if (e.repeat && ["k"," ","m","v","f","?","c"].includes(k)) { e.preventDefault(); return; }
    switch (k) {
      case "k": case " ": toggle(); break;
      case "m": toggleMute(); break;
      case "f": full(); break;
      case "escape": if (page.classList.contains("theatre")) full(); break;
      case "c": browse("index"); break;
      case "?": browse("guide"); break;
      case "v": switchCC(); break;
      case "1": case "2": case "3": compare(["print","neutral","layout"][Number(k)-1]); break;
      case "arrowleft": case "arrowright": jump(frame + (k === "arrowleft" ? -5 : 5)*fps, playing()); break;
      case "home": jump(0, playing()); break;
      case "end": jump(count-1); break;
      case "[": case "]": cut(k === "[" ? -1 : 1); break;
      case ",": case ".": step(k === "," ? -1 : 1); break;
      default: return;
    }
    e.preventDefault();
    quiet();
  }

  $("chapter").append(document.createElement("span"));
  for (const ch of chapters.slice(1)) {
    const tick = document.createElement("i");
    tick.style.left = (ch.start*100/(count-1)).toFixed(4) + "%";
    $("ticks").append(tick);
  }
  for (const [key, name] of Object.entries({
    blocking:"Camera blocking", atlas:"Fleet atlas", skin:"Exterior inspection",
    bench:"Engineering hearing", drives:"Propulsion", history:"Development history"
  })) link("links", links[key], name, "arrow");
  for (const [key, path] of Object.entries(files))
    link(key === "print" || key === "neutral" ? "masters" : "files", path, path, "file", true);
  clips.forEach((clip, i) => {
    const b = document.createElement("button");
    b.innerHTML = svg("play") + "<span></span><time></time>";
    b.querySelector("span").textContent = clip.name;
    b.querySelector("time").textContent = clip.duration;
    b.onclick = () => showClip(i, true);
    $("selection").append(b);
    link("files", clip.file, clip.file, "file", true);
  });
  const caption = records.map((entry, i) => {
    const stamp = f => {
      const ms = Math.round(f*1000/fps);
      return "00:" + pad(Math.floor(ms/60000)) + ":" + pad(Math.floor(ms/1000)%60) +
        "," + String(ms%1000).padStart(3, "0");
    };
    return [i+1, stamp(entry.start) + " --> " + stamp(entry.end), ...entry.lines, "", ""].join("\n");
  }).join("");
  const subLink = URL.createObjectURL(new Blob([caption], {type:"application/x-subrip;charset=utf-8"}));
  link("files", subLink, "Port records · English subtitles", "file");
  $("files").lastElementChild.download = "Port-records.en.srt";

  scrub.max = count-1;
  scrub.addEventListener("pointerdown", () => {
    held = true;
    rolling = playing();
    film.pause();
  });
  scrub.addEventListener("pointermove", e => {
    const r = lane.getBoundingClientRect();
    preview(held ? frame : clamp((e.clientX-r.left)/r.width * count));
  });
  scrub.addEventListener("pointerleave", () => { if (!held) $("preview").hidden = true; });
  scrub.addEventListener("input", () => {
    jump(Number(scrub.value), !held && playing());
    if (held) preview(frame);
  });
  window.addEventListener("pointerup", release);
  window.addEventListener("pointercancel", release);
  $("play").onclick = toggle;
  $("cover").onclick = () => {
    run();
    $("play").focus({preventScroll:true});
  };
  $("clock").onclick = () => { detail = !detail; press($("clock"), detail); syncTime(); };
  $("sound").onclick = toggleMute;
  $("level").oninput = () => { muted = false; volume = Number($("level").value)/100; setLevel(); };
  $("cc").onclick = switchCC;
  $("full").onclick = full;
  document.addEventListener("fullscreenchange", () => theatre(!!document.fullscreenElement));
  $("keys").onclick = () => browse("guide");
  $("clips").onclick = $("tryClips").onclick = () => browse("shorts");
  $("findClip").onclick = () => $("clipPick").click();
  $("clipPick").onchange = () => {
    const file = $("clipPick").files[0];
    if (!file || !excerpt) return;
    const key = clips[clipIndex].file;
    if (chosen[key]) URL.revokeObjectURL(chosen[key]);
    chosen[key] = URL.createObjectURL(file);
    $("clipPick").value = "";
    showClip(clipIndex, true);
  };
  $("studies").onclick = () => browse("desks");
  $("chapter").onclick = $("index").onclick = () => { currentTab = "chapters"; browse("index"); };
  for (const id in index) $(id).onclick = () => options(id);
  for (const id in editions) $(id).onclick = () => compare(id);
  $("close").onclick = () => panel.close();
  panel.addEventListener("click", e => {
    const r = panel.getBoundingClientRect();
    if (e.target === panel && (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom))
      panel.close();
  });
  panel.onclose = () => {
    stopClip();
    if (resume) run();
    resume = false;
  };
  $("attach").onclick = () => $("pick").click();
  $("pick").onchange = () => {
    const file = $("pick").files[0];
    if (!file) return;
    $("pick").value = "";
    const review = which === "print" && file.name === files.review;
    if (!review && file.name !== files[which] && Object.values(files).includes(file.name)) {
      fail("That file belongs to another edition. Choose " + files[fileKey()] + ".");
      return;
    }
    if (which === "print") filmSource = review ? "review" : "print";
    if (chosen[which]) URL.revokeObjectURL(chosen[which]);
    chosen[which] = URL.createObjectURL(file);
    mount(frame, false);
  };
  document.addEventListener("keydown", keys);
  document.addEventListener("pointermove", quiet);
  document.addEventListener("focusin", quiet);
  $("inspect").onclick = () => film.pause();
  edition();
  position(0);
})();
