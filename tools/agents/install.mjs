#!/usr/bin/env node
// install.mjs — connect this computer's coding agents to a glimmer display.
//
//   node tools/agents/install.mjs                 install / update (idempotent)
//   node tools/agents/install.mjs --url http://192.168.1.50 --token abc
//   node tools/agents/install.mjs --uninstall
//
// Run once per machine (Windows, macOS, Linux — only Node is needed). It:
//   1. copies glimmer-hook.mjs to ~/.glimmer/
//   2. writes ~/.glimmer/config.json ({url, token}) — the display's own name,
//      http://glimmer-xxxx.local (L-10: firmware ≥ 0.23 names each display after
//      its MAC, so two displays never share "glimmer.local"). Without --url it
//      finds the display on this network (discover.mjs); with several, it lists
//      them and asks for --url. An IP given is turned into the display's name,
//      which stays the same when DHCP or the Wi-Fi changes.
//   3. merges glimmer's hooks into ~/.claude/settings.json (Claude Code). Other
//      settings and other hooks are left alone; a .bak copy is kept the first
//      time. glimmer has no Codex any more (2026-11-29): hooks an older install
//      left in ~/.codex/hooks.json are taken out.
//   4. sends a test ping and says whether the display answered
//
// Hook template: claude-settings.json next to this file.

import { copyFileSync, existsSync, mkdirSync, readFileSync, writeFileSync, rmSync } from "node:fs";
import { homedir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { findDisplays } from "./discover.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const home = homedir();
const glimmerDir = join(home, ".glimmer");
const hookDst = join(glimmerDir, "glimmer-hook.mjs");
const cfgPath = join(glimmerDir, "config.json");
const MARK = "glimmer-hook";                       // how our entries are recognised

const args = process.argv.slice(2);
const opt = (name) => { const i = args.indexOf(name); return i >= 0 ? args[i + 1] : undefined; };
const uninstall = args.includes("--uninstall");

const readJson = (p, dflt) => { try { return JSON.parse(readFileSync(p, "utf8")); } catch { return dflt; } };
const writeJson = (p, v) => { mkdirSync(dirname(p), { recursive: true }); writeFileSync(p, JSON.stringify(v, null, 2) + "\n"); };

// Forward slashes work in cmd, PowerShell and sh alike; quotes survive spaces.
const command = (agent) => `node "${hookDst.replace(/\\/g, "/")}" ${agent}`;

const isOurs = (group) => (group.hooks || []).some((h) => String(h.command || "").includes(MARK));

// Drop every glimmer entry (old glimmer-hook.sh ones included), then add ours.
function merge(settingsPath, templatePath, agent) {
  if (!existsSync(settingsPath + ".bak") && existsSync(settingsPath))
    copyFileSync(settingsPath, settingsPath + ".bak");
  const s = readJson(settingsPath, {});
  if (existsSync(settingsPath) && Object.keys(s).length === 0 && readFileSync(settingsPath, "utf8").trim())
    throw new Error(`${settingsPath} is not valid JSON — fix it first, nothing was changed`);
  s.hooks = s.hooks || {};
  for (const ev of Object.keys(s.hooks)) {
    s.hooks[ev] = (s.hooks[ev] || []).filter((g) => !isOurs(g));
    if (!s.hooks[ev].length) delete s.hooks[ev];
  }
  if (!uninstall && templatePath) {   // no template: only take ours out
    const tpl = readJson(templatePath, {}).hooks || {};
    for (const [ev, groups] of Object.entries(tpl)) {
      const mine = groups.map((g) => ({ ...g, hooks: g.hooks.map((h) => ({ ...h, command: command(agent) })) }));
      s.hooks[ev] = [...(s.hooks[ev] || []), ...mine];
    }
  }
  if (!Object.keys(s.hooks).length) delete s.hooks;
  writeJson(settingsPath, s);
  return settingsPath;
}

async function ping(url, token) {
  const headers = { "Content-Type": "application/json" };
  if (token) headers.Authorization = `Bearer ${token}`;
  try {
    // An event the device ignores: proves reachability without touching the screen.
    const r = await fetch(`${url}/hook?agent=claude`, { method: "POST", headers, body: '{"event":"ping"}',
                                                        signal: AbortSignal.timeout(4000) });
    return r.status;
  } catch (e) { return e.cause?.code || e.name; }
}

// The display's own name for an address that reaches a glimmer display (IP or name); the address itself on
// old firmware (no own name) or a display that wants a token; null when no glimmer display answers there.
// Two tries of 6 s: during a TLS fetch the ESP8266 ignores HTTP for a few seconds.
async function reach(url, token) {
  for (let i = 0; i < 2; i++) {
    try {
      const r = await fetch(`${url}/api/state`, { headers: token ? { Authorization: `Bearer ${token}` } : {},
                                                 signal: AbortSignal.timeout(6000) });
      if (r.status === 401) return url;
      if (!r.ok) continue;
      const s = await r.json();
      if (typeof s.fw !== "string" || !s.fw.includes("glimmer")) return null;
      return s.host ? `http://${s.host}.local` : url;
    } catch {}
  }
  return null;
}
const pinned = async (url, token) => (await reach(url, token)) || url;

// Where the hooks go: --url, else the configured one while a display still answers there, else the one display
// found on this network. A saved address that no longer answers (DHCP gave the display a new IP, hooks pinned by
// IP before L-10) is NOT kept: every event went nowhere, silently, and the project board stayed empty (L-15).
async function chooseUrl(prev, token) {
  const given = opt("--url");
  if (given) {
    const url = given.replace(/\/+$/, "");
    const name = await reach(url, token);
    if (!name || name === url) return url;
    // The display's own name, unless this network drops mDNS: then the address that does reach it.
    return (await reach(name, token)) ? name : url;
  }
  const saved = prev.url && prev.url !== "http://glimmer.local" ? prev.url : "";
  const keep = saved && await reach(saved, token);
  if (keep) return keep;
  if (saved) console.log(`${saved} no longer answers — looking for the display on this network`);
  const found = await findDisplays({ token });
  if (found.length === 1) return found[0].url;
  if (found.length > 1) {
    console.error("Several glimmer displays on this network — pick one with --url:");
    for (const d of found)
      console.error(`  node tools/agents/install.mjs --url ${d.url}    (ip ${d.ip}, fw ${d.fw})`);
    process.exit(2);
  }
  // Nothing answers now (display off / elsewhere): a saved own name still finds it wherever it comes back; a bare
  // IP is only right on the network it was taken on, so it is not kept.
  if (saved && new URL(saved).hostname.endsWith(".local")) {
    console.log(`no display found on this network — keeping ${saved}`);
    return saved;
  }
  console.log("no display found on this network — using http://glimmer.local (rerun with --url http://<device-ip>)");
  return "http://glimmer.local";
}

async function main() {
  const done = [];
  if (uninstall) {
    done.push(merge(join(home, ".claude", "settings.json"), join(here, "claude-settings.json"), "claude"));
    if (existsSync(join(home, ".codex", "hooks.json"))) done.push(merge(join(home, ".codex", "hooks.json"), null, "codex"));
    rmSync(glimmerDir, { recursive: true, force: true });
    console.log("glimmer hooks removed from:\n  " + done.join("\n  ") + `\nand ${glimmerDir} deleted.`);
    return;
  }

  mkdirSync(glimmerDir, { recursive: true });
  copyFileSync(join(here, "glimmer-hook.mjs"), hookDst);
  const prev = readJson(cfgPath, {});
  const cfg = {
    url: "",
    token: opt("--token") ?? prev.token ?? "",
  };
  cfg.url = (await chooseUrl(prev, cfg.token)).replace(/\/+$/, "");
  writeJson(cfgPath, cfg);

  done.push(merge(join(home, ".claude", "settings.json"), join(here, "claude-settings.json"), "claude"));
  if (existsSync(join(home, ".codex", "hooks.json")))    // an older install's Codex hooks
    done.push(merge(join(home, ".codex", "hooks.json"), null, "codex") + " (glimmer hooks removed)");

  const status = await ping(cfg.url, cfg.token);
  console.log(`hook:    ${hookDst}\nconfig:  ${cfgPath}  (url ${cfg.url}${cfg.token ? ", token set" : ""})`);
  console.log("hooks in:\n  " + done.join("\n  "));
  if (status === 200) console.log(`display: OK — ${cfg.url} answered. Start a new agent session to see it.`);
  else if (status === 401) console.log(`display: reachable but wants a token — rerun with --token <api token>`);
  else console.log(`display: no answer from ${cfg.url} (${status}). Same Wi-Fi? Else rerun with --url http://<device-ip>`);
}

main().catch((e) => { console.error("install failed:", e.message); process.exit(1); });
