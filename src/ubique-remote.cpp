#include "ubique-remote.h"
#include "ubique-hud.h"
#include "ubique-scenes.h"
#include "ubique-fishing.h"
#include "ubique-input.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#endif

#include <obs-module.h>

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QMetaObject>
#include <QSettings>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace UbiqueRemote {

// ============================================================================
//  SELF-CONTAINED MOBILE-FIRST UBIQUE REMOTE PWA (Neo-Tactile Swiss Design)
// ============================================================================
static const char *REMOTE_HTML_CSS = R"UBIQUE_CSS(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#0A0D13">
<title>UBIQUE Remote</title>
<style>
  :root {
    --bg: #0A0D13;
    --surface: #151923;
    --surface2: #1E2433;
    --white-tile: #F5F7FB;
    --ink: #0B0E14;
    --text: #F2F5FA;
    --muted: #8E99AD;
    --border: rgba(255,255,255,0.08);
    --hero: #F27B52;
    --acc: #EC5B2A;
    --sig: #DDF85A;
    --sig-fg: #0B0E14;
    --danger: #DC2626;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; user-select: none; }
  html, body {
    margin: 0; padding: 0; background: var(--bg); color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Inter", "Segoe UI", Roboto, sans-serif;
    min-height: 100%; overflow-x: hidden;
  }
  .mono { font-family: ui-monospace, "Cascadia Mono", SFMono-Regular, Menlo, monospace; font-variant-numeric: tabular-nums; }
  .app {
    max-width: 540px; margin: 0 auto;
    padding: calc(14px + env(safe-area-inset-top)) 16px calc(98px + env(safe-area-inset-bottom)) 16px;
    display: flex; flex-direction: column; gap: 14px;
  }

  /* Top Editorial Header (Circular icon buttons like reference) */
  .hdr {
    display: flex; align-items: center; justify-content: space-between; gap: 10px;
  }
  .hdr-left { display: flex; align-items: center; gap: 10px; }
  .logo-pill {
    display: flex; align-items: center; gap: 9px;
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 99px; padding: 6px 15px 6px 9px; height: 40px;
  }
  .logo-svg { width: 24px; height: 24px; color: #FFFFFF; flex-shrink: 0; display: block; }
  .logo-name { font-size: 13px; font-weight: 800; letter-spacing: 2.0px; color: var(--text); line-height: 1; padding-top: 1px; }
  .hdr-actions { display: flex; align-items: center; gap: 8px; }
  .icon-circle {
    width: 40px; height: 40px; border-radius: 50%; border: none;
    background: var(--white-tile); color: var(--ink);
    display: flex; align-items: center; justify-content: center; cursor: pointer;
    transition: transform 90ms ease, background 150ms ease, color 150ms ease;
  }
  .icon-circle:active { transform: scale(0.93); }
  .icon-circle.on { background: var(--hero); color: var(--ink); }
  .icon-circle.dark { background: var(--surface); color: var(--text); border: 1px solid var(--border); }

  /* Signature Hero Accent Card (Screen 2 center card!) */
  .hero-card {
    background: var(--hero); color: var(--ink);
    border-radius: 26px; padding: 18px 18px 16px 18px;
    display: flex; flex-direction: column; gap: 14px;
    box-shadow: 0 18px 40px rgba(0,0,0,0.38);
    transition: background 220ms ease;
  }
  .hero-top { display: flex; align-items: center; justify-content: space-between; gap: 8px; }
  .hero-badges { display: flex; align-items: center; gap: 8px; }
  .hero-orb {
    width: 32px; height: 32px; border-radius: 50%; background: var(--ink);
    display: flex; align-items: center; justify-content: center;
  }
  .live-dot { width: 9px; height: 9px; border-radius: 50%; background: #64748B; }
  .live-dot.live { background: #EF4444; box-shadow: 0 0 10px #EF4444; animation: pulse 1.3s infinite; }
  .live-dot.rec { background: var(--sig); }
  .live-dot.ok { background: var(--sig); }
  @keyframes pulse { 0%,100% { opacity: 1; } 50% { opacity: 0.35; } }
  .hero-pill {
    background: var(--ink); color: #FFFFFF; border-radius: 99px;
    padding: 6px 13px; font-size: 13px; font-weight: 800; letter-spacing: 0.2px;
  }
  .hero-arrow { font-size: 20px; font-weight: 400; color: var(--ink); opacity: 0.85; line-height: 1; }
  .hero-scene {
    font-size: 24px; font-weight: 800; letter-spacing: -0.6px; line-height: 1.15;
    white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
  }

  /* Signature Diagonal-Hatched VU / Progress Bar from Reference */
  .hatch-bar {
    position: relative; height: 22px; border-radius: 11px; overflow: hidden;
    background: repeating-linear-gradient(
      -52deg,
      rgba(11,14,20,0.22) 0px, rgba(11,14,20,0.22) 2px,
      transparent 2px, transparent 6px
    );
    border: 1px solid rgba(11,14,20,0.16);
  }
  .hatch-fill {
    height: 100%; width: 12%; border-radius: 10px;
    background: linear-gradient(90deg, #0B0E14 0%, #263144 100%);
    transition: width 110ms ease-out;
  }
  .hatch-fill.muted { background: #DC2626; width: 100% !important; }
  .hero-meta {
    display: flex; align-items: flex-end; justify-content: space-between; gap: 12px;
  }
  .hm-col { display: flex; flex-direction: column; gap: 1px; }
  .hm-col.right { text-align: right; }
  .hm-lbl { font-size: 11px; font-weight: 600; opacity: 0.65; }
  .hm-val { font-size: 15px; font-weight: 800; letter-spacing: -0.2px; }

  /* 3 Pure-White Tactile Action Tiles (Documents / Plans / Download style) */
  .white-tiles { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
  .wtile {
    position: relative; overflow: hidden;
    background: var(--white-tile); color: var(--ink); border: none;
    border-radius: 20px; padding: 14px 8px 13px 8px;
    display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 7px;
    cursor: pointer; transition: transform 90ms ease, background 150ms ease, color 150ms ease;
    min-height: 82px;
  }
  .wtile:active { transform: scale(0.95); }
  .wtile.danger { background: var(--danger); color: #FFFFFF; }
  .wtile.active { background: var(--hero); color: var(--ink); }
  .wtile-lbl { font-size: 12px; font-weight: 700; letter-spacing: -0.1px; }
  .wtile-sub { font-size: 9.5px; font-weight: 600; opacity: 0.58; margin-top: -4px; }
  .hold-fill {
    position: absolute; left: 0; top: 0; bottom: 0; width: 0%;
    background: rgba(11,14,20,0.18); pointer-events: none; transition: width 0ms linear;
  }
  .wtile.danger .hold-fill { background: rgba(255,255,255,0.24); }
  .wtile.holding .hold-fill { width: 100%; transition: width 700ms linear; }

  /* Section Titles */
  .sec-hdr {
    display: flex; align-items: center; justify-content: space-between;
    padding: 2px 4px 0 4px;
  }
  .sec-title { font-size: 13px; font-weight: 700; color: var(--text); letter-spacing: -0.1px; }
  .sec-sub { font-size: 10px; font-weight: 700; letter-spacing: 0.9px; color: var(--muted); text-transform: uppercase; }

  /* Chunky Rounded-Square Pads (D / M / Y style from Screen 3!) */
  .pad-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }
  .pad-grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
  .pad-grid-5 { display: grid; grid-template-columns: repeat(5, 1fr); gap: 7px; }
  @media (min-width: 460px) { .scenes-grid { grid-template-columns: repeat(3, 1fr); } }
  .pad {
    background: var(--surface2); color: var(--text); border: 1px solid var(--border);
    border-radius: 16px; padding: 13px 10px; font-size: 13px; font-weight: 700;
    text-align: center; cursor: pointer; min-height: 48px;
    display: flex; align-items: center; justify-content: center; gap: 6px;
    transition: transform 80ms ease, background 140ms ease, color 140ms ease;
  }
  .pad:active { transform: scale(0.96); }
  .pad.active { background: var(--white-tile); color: var(--ink); border-color: var(--white-tile); }
  .pad.accent { background: var(--hero); color: var(--ink); border-color: var(--hero); }
  .pad.compact { min-height: 40px; padding: 8px 6px; font-size: 11.5px; border-radius: 13px; }

  /* Dark List Cards (Ref Code DOC style from Screen 2 bottom!) */
  .list-stack { display: flex; flex-direction: column; gap: 9px; }
  .mix-card {
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 19px; padding: 12px 14px;
    display: flex; align-items: center; gap: 12px;
  }
  .mix-badge {
    width: 42px; height: 42px; border-radius: 13px; border: none;
    background: var(--surface2); color: var(--text);
    display: flex; flex-direction: column; align-items: center; justify-content: center;
    font-size: 9.5px; font-weight: 800; letter-spacing: 0.4px; cursor: pointer; flex-shrink: 0;
    transition: background 140ms ease, color 140ms ease;
  }
  .mix-badge.muted { background: var(--danger); color: #FFFFFF; }
  .mix-main { flex: 1; min-width: 0; display: flex; flex-direction: column; gap: 7px; }
  .mix-top { display: flex; align-items: center; justify-content: space-between; gap: 8px; }
  .mix-name { font-size: 13.5px; font-weight: 700; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .mix-pct { font-size: 12px; font-weight: 700; color: var(--muted); }

  /* Hatched Touch Range Sliders */
  .sl-card {
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 19px; padding: 13px 15px; display: flex; flex-direction: column; gap: 12px;
  }
  .sl-item { display: flex; flex-direction: column; gap: 6px; }
  .sl-top { display: flex; justify-content: space-between; font-size: 12.5px; }
  .sl-lbl { color: var(--muted); font-weight: 600; }
  .sl-val { color: var(--text); font-weight: 700; }
  input[type=range] {
    -webkit-appearance: none; appearance: none; width: 100%; height: 10px;
    border-radius: 99px; outline: none;
    background: repeating-linear-gradient(
      -52deg,
      rgba(255,255,255,0.14) 0px, rgba(255,255,255,0.14) 2px,
      rgba(255,255,255,0.04) 2px, rgba(255,255,255,0.04) 6px
    );
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none; appearance: none; width: 22px; height: 22px;
    border-radius: 50%; background: var(--white-tile); border: 3px solid var(--hero);
    box-shadow: 0 2px 8px rgba(0,0,0,0.45); cursor: pointer;
  }

  /* Floating Light Pill Bottom Dock (Screen 3 bottom bar!) */
  .dock-wrap {
    position: fixed; left: 0; right: 0; bottom: 0;
    padding: 0 18px calc(14px + env(safe-area-inset-bottom)) 18px;
    display: flex; justify-content: center; pointer-events: none; z-index: 50;
  }
  .dock {
    pointer-events: auto; width: 100%; max-width: 340px;
    background: #EAEEF5; border-radius: 99px; padding: 5px;
    display: grid; grid-template-columns: repeat(2, 1fr); gap: 5px;
    box-shadow: 0 12px 32px rgba(0,0,0,0.45);
  }
  .dock-btn {
    border: none; background: transparent; color: #525E75;
    border-radius: 99px; padding: 11px 14px; font-size: 13px; font-weight: 700;
    display: flex; align-items: center; justify-content: center; gap: 7px;
    cursor: pointer; transition: background 150ms ease, color 150ms ease;
  }
  .dock-btn.active {
    background: #FFFFFF; color: #0B0E14;
    box-shadow: 0 2px 8px rgba(11,14,20,0.10);
  }

  .page { display: none; flex-direction: column; gap: 14px; }
  .page.active { display: flex; }
  .offline-banner {
    display: none; background: rgba(220,38,38,0.18); border: 1px solid rgba(220,38,38,0.45);
    color: #FCA5A5; border-radius: 14px; padding: 9px 12px; font-size: 12px; font-weight: 600; text-align: center;
  }
  .offline-banner.show { display: block; }
</style>
</head>
)UBIQUE_CSS";

static const char *REMOTE_HTML_BODY = R"UBIQUE_BODY(
<body>
<div class="app">
  <div id="offBanner" class="offline-banner">Нет связи с OBS — проверь Wi-Fi и что OBS запущен</div>

  <!-- Top Editorial Header -->
  <div class="hdr">
    <div class="hdr-left">
      <div class="logo-pill">
        <svg class="logo-svg" viewBox="0 0 128 128" fill="none">
          <path fill="currentColor" d="M62 20 C91 18 112 39 111 66 C110 88 94 103 73 103 C68 103 63 102 58 100 C54 103 48 104 42 103 C37 102 35 100 34 95 L34 89 C36 94 39 97 44 97 C49 97 53 96 56 93 C60 88 61 81 66 78 C76 74 83 66 84 55 C85 41 77 28 62 20 Z"/>
          <path fill="currentColor" d="M21 76 C22 83 27 88 34 89 C29 85 26 81 21 76 Z"/>
          <path fill-rule="evenodd" clip-rule="evenodd" fill="currentColor" d="M33 56 C39 55 44 60 44 68 C44 75 39 80 33 79 C27 78 24 72 25 65 C25 59 28 56 33 56 Z M35 64 m-2.3 0 a2.3 2.3 0 1 0 4.6 0 a2.3 2.3 0 1 0 -4.6 0"/>
          <path fill-rule="evenodd" clip-rule="evenodd" fill="currentColor" d="M59 56 C67 56 72 62 72 70 C72 79 65 84 57 83 C49 82 46 75 47 67 C48 60 53 56 59 56 Z M58 65 m-3.0 0 a3.0 3.0 0 1 0 6.0 0 a3.0 3.0 0 1 0 -6.0 0"/>
          <path fill="currentColor" d="M44 77 L38 89 C40 90 43 89 44.5 87.5 C46 89 49 90 50.5 88.5 L44 77 Z"/>
        </svg>
        <span class="logo-name">UBIQUE</span>
      </div>
    </div>
    <div class="hdr-actions">
      <button id="hdrBlur" class="icon-circle dark" title="Privacy Blur">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg>
      </button>
      <button id="hdrHud" class="icon-circle dark" title="HUD Чат">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><rect x="2" y="3" width="20" height="14" rx="2"/><path d="M8 21h8M12 17v4"/></svg>
      </button>
    </div>
  </div>

  <!-- TAB 1: ЭФИР И ЗВУК -->
  <div id="pageMain" class="page active">
    <!-- Signature Hero Card -->
    <div class="hero-card">
      <div class="hero-top">
        <div class="hero-badges">
          <div class="hero-orb"><span id="liveDot" class="live-dot ok"></span></div>
          <span id="livePill" class="hero-pill mono">READY</span>
        </div>
        <span class="hero-arrow">↗</span>
      </div>

      <div id="heroScene" class="hero-scene">Загрузка сцен...</div>

      <div class="hatch-bar">
        <div id="heroVu" class="hatch-fill"></div>
      </div>

      <div class="hero-meta">
        <div class="hm-col">
          <span class="hm-lbl">Микрофон</span>
          <span id="heroMicVal" class="hm-val mono">Тишина</span>
        </div>
        <div class="hm-col right">
          <span id="heroFpsLbl" class="hm-lbl">Кадры</span>
          <span id="heroFpsVal" class="hm-val mono">60 FPS</span>
        </div>
      </div>
    </div>

    <!-- 3 Crisp White Action Tiles -->
    <div class="white-tiles">
      <button id="btnMicHero" class="wtile">
        <svg width="21" height="21" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><path d="M12 2a3 3 0 0 0-3 3v7a3 3 0 0 0 6 0V5a3 3 0 0 0-3-3z"/><path d="M19 10v2a7 7 0 0 1-14 0v-2"/><line x1="12" y1="19" x2="12" y2="22"/></svg>
        <span id="micTileLbl" class="wtile-lbl">Микрофон</span>
        <span id="micTileSub" class="wtile-sub">включён</span>
      </button>

      <button id="btnStream" class="wtile">
        <div class="hold-fill"></div>
        <svg width="21" height="21" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="2"/><path d="M16.24 7.76a6 6 0 0 1 0 8.49m-8.48-.01a6 6 0 0 1 0-8.49m11.31-2.82a10 10 0 0 1 0 14.14m-14.14 0a10 10 0 0 1 0-14.14"/></svg>
        <span id="streamLbl" class="wtile-lbl">Стрим</span>
        <span class="wtile-sub">зажми 0.7с</span>
      </button>

      <button id="btnRec" class="wtile">
        <div class="hold-fill"></div>
        <svg width="21" height="21" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="3.5" fill="currentColor"/></svg>
        <span id="recLbl" class="wtile-lbl">Запись</span>
        <span class="wtile-sub">зажми 0.7с</span>
      </button>
    </div>

    <!-- Scenes Grid -->
    <div class="sec-hdr">
      <span class="sec-title">Сцены OBS</span>
      <span class="sec-sub">SCENES</span>
    </div>
    <div id="scenesGrid" class="pad-grid scenes-grid"></div>

    <!-- Voice & FX -->
    <div class="sec-hdr">
      <span class="sec-title">Обработка голоса</span>
      <span class="sec-sub">UBIQUE VOICE</span>
    </div>
    <div class="pad-grid-5">
      <button id="btnVoiceAB" class="pad compact">VOICE</button>
      <button class="pad compact fx-btn" data-fx="0">Чист</button>
      <button class="pad compact fx-btn" data-fx="1">Рация</button>
      <button class="pad compact fx-btn" data-fx="2">Зал</button>
      <button class="pad compact fx-btn" data-fx="3">Мега</button>
    </div>

    <!-- Audio Mixer -->
    <div class="sec-hdr">
      <span class="sec-title">Микшер громкости</span>
      <span class="sec-sub">AUDIO MIXER</span>
    </div>
    <div id="mixerList" class="list-stack"></div>
  </div>

  <!-- TAB 2: PNGTUBER -->
  <div id="pagePng" class="page">
    <div class="sec-hdr">
      <span class="sec-title">Режим отображения</span>
      <span class="sec-sub">MODE &amp; GUARD</span>
    </div>
    <div class="pad-grid">
      <button id="btnModeCam" class="pad">Камера</button>
      <button id="btnModePng" class="pad">PNGTuber</button>
    </div>

    <div class="sec-hdr">
      <span class="sec-title">Эмоции</span>
      <span class="sec-sub">EXPRESSIONS</span>
    </div>
    <div class="pad-grid-3">
      <button class="pad compact emo-btn" data-emo="0">Обычная</button>
      <button class="pad compact emo-btn" data-emo="1">1 · Смех</button>
      <button class="pad compact emo-btn" data-emo="2">2 · Злость</button>
      <button class="pad compact emo-btn" data-emo="3">3 · Шок</button>
      <button class="pad compact emo-btn" data-emo="4">4 · AFK</button>
    </div>

    <div class="sec-hdr">
      <span class="sec-title">Настройки PNGTuber</span>
      <span class="sec-sub">LIVE TUNE</span>
    </div>
    <div id="pngSliders" class="sl-card"></div>

    <div class="sec-hdr">
      <span class="sec-title">Быстрые слоты</span>
      <span class="sec-sub">PRESETS</span>
    </div>
    <div class="pad-grid-3">
      <button class="pad compact slot-btn" data-slot="1">Слот 1</button>
      <button class="pad compact slot-btn" data-slot="2">Слот 2</button>
      <button class="pad compact slot-btn" data-slot="3">Слот 3</button>
    </div>
  </div>
</div>

<!-- Floating White Pill Bottom Navigation -->
<div class="dock-wrap">
  <div class="dock">
    <button id="tabMain" class="dock-btn active">
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><line x1="4" y1="21" x2="4" y2="14"/><line x1="4" y1="10" x2="4" y2="3"/><line x1="12" y1="21" x2="12" y2="12"/><line x1="12" y1="8" x2="12" y2="3"/><line x1="20" y1="21" x2="20" y2="16"/><line x1="20" y1="12" x2="20" y2="3"/><line x1="1" y1="14" x2="7" y2="14"/><line x1="9" y1="8" x2="15" y2="8"/><line x1="17" y1="16" x2="23" y2="16"/></svg>
      <span>Эфир</span>
    </button>
    <button id="tabPng" class="dock-btn">
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="10"/><path d="M8 14s1.5 2 4 2 4-2 4-2"/><line x1="9" y1="9" x2="9.01" y2="9"/><line x1="15" y1="9" x2="15.01" y2="9"/></svg>
      <span>PNGTuber</span>
    </button>
  </div>
</div>
)UBIQUE_BODY";

static const char *REMOTE_HTML_SCRIPT = R"UBIQUE_JS(
<script>
const HERO_PALETTES = [
  '#F27B52', // 0: Nodal Signature (Luminous Coral)
  '#96DCE6', // 1: Carbon Cyan (Ice Pastel Cyan — exact reference!)
  '#B8A4FA', // 2: Midnight Twitch (Soft Iris)
  '#73E2B7', // 3: Tactical Stealth (Mint Emerald)
  '#F8C35C'  // 4: Warm Analog (Soft Amber Gold)
];

const PNG_PARAMS = [
  { key: 'audio_threshold', label: 'Порог голоса', min: -80, max: 0, step: 0.5, unit: ' дБ', dec: 1 },
  { key: 'avatar_scale',    label: 'Масштаб модельки', min: 0.2, max: 2.5, step: 0.05, unit: 'x', dec: 2 },
  { key: 'anim_breath',     label: 'Дыхание', min: 0, max: 0.12, step: 0.005, unit: '', dec: 3 },
  { key: 'anim_bounce',     label: 'Прыжок при речи', min: 0, max: 0.25, step: 0.01, unit: '', dec: 2 },
  { key: 'anim_sway',       label: 'Покачивание', min: 0, max: 10, step: 0.5, unit: '°', dec: 1 },
  { key: 'idle_dim_amp',    label: 'Затемнение в тишине', min: 0, max: 0.8, step: 0.05, unit: '', dec: 2 }
];

let curState = null;
let draggingKeys = new Set();
let lastSendTs = {};

function buzz(ms = 14) { if (navigator.vibrate) try { navigator.vibrate(ms); } catch(e){} }

async function sendAction(payload) {
  try {
    await fetch('/api/action', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload)
    });
  } catch (e) {}
}

function sendThrottled(id, payload, intervalMs = 55) {
  const now = Date.now();
  if (!lastSendTs[id] || now - lastSendTs[id] >= intervalMs) {
    lastSendTs[id] = now;
    sendAction(payload);
  }
}

function fmtTime(s) {
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60;
  const p = n => String(n).padStart(2, '0');
  return h > 0 ? `${h}:${p(m)}:${p(sec)}` : `${p(m)}:${p(sec)}`;
}

function bindHold(el, onConfirm) {
  let t = null;
  const start = (e) => {
    e.preventDefault();
    el.classList.add('holding');
    t = setTimeout(() => {
      el.classList.remove('holding');
      buzz(35);
      onConfirm();
      t = null;
    }, 700);
  };
  const cancel = () => {
    el.classList.remove('holding');
    if (t) { clearTimeout(t); t = null; }
  };
  el.addEventListener('pointerdown', start);
  el.addEventListener('pointerup', cancel);
  el.addEventListener('pointerleave', cancel);
  el.addEventListener('pointercancel', cancel);
}

// Build PNGTuber sliders once
const pngSlWrap = document.getElementById('pngSliders');
PNG_PARAMS.forEach(p => {
  const row = document.createElement('div');
  row.className = 'sl-item';
  row.innerHTML = `<div class="sl-top"><span class="sl-lbl">${p.label}</span><span class="sl-val mono" id="pv_${p.key}">—</span></div>
    <input type="range" id="ps_${p.key}" min="${p.min}" max="${p.max}" step="${p.step}">`;
  const sl = row.querySelector('input');
  const valEl = row.querySelector('.sl-val');
  sl.addEventListener('pointerdown', () => draggingKeys.add('png:' + p.key));
  const endDrag = () => {
    draggingKeys.delete('png:' + p.key);
    sendAction({ type: 'png_param', key: p.key, value: parseFloat(sl.value) });
  };
  sl.addEventListener('pointerup', endDrag);
  sl.addEventListener('change', endDrag);
  sl.addEventListener('input', () => {
    const v = parseFloat(sl.value);
    valEl.textContent = v.toFixed(p.dec) + p.unit;
    sendThrottled('png:' + p.key, { type: 'png_param', key: p.key, value: v }, 55);
  });
  pngSlWrap.appendChild(row);
});

// Bottom dock tabs
document.getElementById('tabMain').onclick = () => {
  buzz(10);
  document.getElementById('tabMain').classList.add('active');
  document.getElementById('tabPng').classList.remove('active');
  document.getElementById('pageMain').classList.add('active');
  document.getElementById('pagePng').classList.remove('active');
};
document.getElementById('tabPng').onclick = () => {
  buzz(10);
  document.getElementById('tabPng').classList.add('active');
  document.getElementById('tabMain').classList.remove('active');
  document.getElementById('pagePng').classList.add('active');
  document.getElementById('pageMain').classList.remove('active');
};

// Actions
bindHold(document.getElementById('btnStream'), () => sendAction({ type: 'stream_toggle' }));
bindHold(document.getElementById('btnRec'), () => sendAction({ type: 'record_toggle' }));

document.getElementById('btnMicHero').onclick = () => {
  buzz(18);
  if (curState && curState.primaryMic) {
    sendAction({ type: 'audio_mute', name: curState.primaryMic, muted: !curState.micMuted });
  }
};
document.getElementById('hdrBlur').onclick = () => { buzz(18); sendAction({ type: 'blur_toggle' }); };
document.getElementById('hdrHud').onclick = () => { buzz(14); sendAction({ type: 'hud_toggle' }); };
document.getElementById('btnVoiceAB').onclick = () => { buzz(14); sendAction({ type: 'voice_toggle' }); };
document.querySelectorAll('.fx-btn').forEach(b => {
  b.onclick = () => { buzz(14); sendAction({ type: 'voice_fx', fx: parseInt(b.dataset.fx, 10) }); };
});
document.getElementById('btnModeCam').onclick = () => { buzz(14); sendAction({ type: 'mode', mode: 0 }); };
document.getElementById('btnModePng').onclick = () => { buzz(14); sendAction({ type: 'mode', mode: 1 }); };
document.querySelectorAll('.emo-btn').forEach(b => {
  b.onclick = () => { buzz(14); sendAction({ type: 'emotion', emo: parseInt(b.dataset.emo, 10) }); };
});
document.querySelectorAll('.slot-btn').forEach(b => {
  b.onclick = () => { buzz(18); sendAction({ type: 'load_slot', slot: parseInt(b.dataset.slot, 10) }); };
});

function applyTheme(t) {
  if (!t) return;
  const r = document.documentElement.style;
  const sch = Math.max(0, Math.min(HERO_PALETTES.length - 1, t.scheme || 0));
  r.setProperty('--hero', HERO_PALETTES[sch]);
  r.setProperty('--acc', t.accent || '#EC5B2A');
  r.setProperty('--sig', t.signal || '#DDF85A');
  r.setProperty('--sig-fg', t.signalFg || '#0B0E14');
}

let lastScenesKey = '';
let lastMixerKey = '';

function renderState(s) {
  curState = s;
  applyTheme(s.theme);

  // Header quick icon circles
  const hb = document.getElementById('hdrBlur');
  hb.classList.toggle('on', !!s.privacyBlur);
  hb.classList.toggle('dark', !s.privacyBlur);
  const hh = document.getElementById('hdrHud');
  hh.classList.toggle('on', !!s.hudVisible);
  hh.classList.toggle('dark', !s.hudVisible);

  // Hero Card
  const dot = document.getElementById('liveDot');
  dot.className = 'live-dot ' + (s.streaming ? 'live' : (s.recording ? 'rec' : 'ok'));
  document.getElementById('livePill').textContent = s.streaming
    ? ('LIVE · ' + fmtTime(s.streamSec || 0))
    : (s.recording ? ('REC · ' + fmtTime(s.streamSec || 0)) : 'READY');
  document.getElementById('heroScene').textContent = s.currentScene || 'OBS Studio';

  // Signature Hatched Mic VU Bar
  const vu = document.getElementById('heroVu');
  const db = (typeof s.micDb === 'number') ? s.micDb : -100;
  const pct = Math.max(4, Math.min(100, Math.round(((db + 65) / 65) * 100)));
  vu.classList.toggle('muted', !!s.micMuted);
  if (!s.micMuted) vu.style.width = pct + '%';

  document.getElementById('heroMicVal').textContent = s.micMuted
    ? 'ЗАГЛУШЕН'
    : (db <= -90 ? 'Тишина' : `${db.toFixed(1)} дБ`);

  const dr = s.dropped || 0;
  document.getElementById('heroFpsLbl').textContent = dr > 0 ? `Дропы: ${dr}` : 'Кадры';
  document.getElementById('heroFpsVal').textContent = `${Math.round(s.fps || 60)} FPS`;

  // 3 White Action Tiles
  const micBtn = document.getElementById('btnMicHero');
  micBtn.classList.toggle('danger', !!s.micMuted);
  document.getElementById('micTileLbl').textContent = s.micMuted ? 'В МЬЮТЕ' : 'Микрофон';
  document.getElementById('micTileSub').textContent = s.micMuted ? 'нажми вкл' : (s.talking ? 'говоришь' : 'включён');

  const bs = document.getElementById('btnStream');
  bs.classList.toggle('danger', !!s.streaming);
  document.getElementById('streamLbl').textContent = s.streaming ? 'Стоп стрим' : 'Стрим';

  const br = document.getElementById('btnRec');
  br.classList.toggle('active', !!s.recording);
  document.getElementById('recLbl').textContent = s.recording ? 'Стоп запись' : 'Запись';

  // Scenes Grid
  const scenes = s.scenes || [];
  const scKey = scenes.join('|');
  const sg = document.getElementById('scenesGrid');
  if (scKey !== lastScenesKey) {
    lastScenesKey = scKey;
    sg.innerHTML = '';
    scenes.forEach(name => {
      const b = document.createElement('button');
      b.className = 'pad';
      b.dataset.scene = name;
      b.textContent = name;
      b.onclick = () => { buzz(15); sendAction({ type: 'scene', name }); };
      sg.appendChild(b);
    });
  }
  sg.querySelectorAll('.pad').forEach(b => {
    b.classList.toggle('active', b.dataset.scene === s.currentScene);
  });

  // Voice A/B & FX
  const vBtn = document.getElementById('btnVoiceAB');
  vBtn.classList.toggle('accent', !!s.voiceEnabled);
  vBtn.style.opacity = s.hasVoice ? '1' : '0.45';
  document.querySelectorAll('.fx-btn').forEach(b => {
    b.classList.toggle('active', parseInt(b.dataset.fx, 10) === (s.voiceFx || 0));
  });

  // Audio Mixer (Dark List Cards)
  const audio = s.audio || [];
  const mk = audio.map(a => a.name).join('|');
  const ml = document.getElementById('mixerList');
  if (mk !== lastMixerKey) {
    lastMixerKey = mk;
    ml.innerHTML = '';
    audio.forEach((a, idx) => {
      const card = document.createElement('div');
      card.className = 'mix-card';
      card.innerHTML = `
        <button class="mix-badge" id="mm_${idx}">ВКЛ</button>
        <div class="mix-main">
          <div class="mix-top">
            <span class="mix-name"></span>
            <span class="mix-pct mono" id="mv_${idx}">100%</span>
          </div>
          <input type="range" id="ms_${idx}" min="0" max="100" step="1" value="100">
        </div>`;
      card.querySelector('.mix-name').textContent = a.name || '';
      const sl = card.querySelector('input');
      const val = card.querySelector('.mix-pct');
      const mb = card.querySelector('.mix-badge');
      const dragId = 'mix:' + a.name;
      sl.addEventListener('pointerdown', () => draggingKeys.add(dragId));
      const endM = () => {
        draggingKeys.delete(dragId);
        sendAction({ type: 'audio_vol', name: a.name, pct: parseInt(sl.value, 10) });
      };
      sl.addEventListener('pointerup', endM);
      sl.addEventListener('change', endM);
      sl.addEventListener('input', () => {
        val.textContent = sl.value + '%';
        sendThrottled(dragId, { type: 'audio_vol', name: a.name, pct: parseInt(sl.value, 10) }, 55);
      });
      mb.onclick = () => {
        buzz(15);
        sendAction({ type: 'audio_mute', name: a.name, muted: !mb.classList.contains('muted') });
      };
      ml.appendChild(card);
    });
  }
  audio.forEach((a, idx) => {
    const sl = document.getElementById('ms_' + idx);
    const val = document.getElementById('mv_' + idx);
    const mb = document.getElementById('mm_' + idx);
    if (sl && !draggingKeys.has('mix:' + a.name)) {
      sl.value = a.pct;
      val.textContent = a.pct + '%';
    }
    if (mb) {
      mb.classList.toggle('muted', !!a.muted);
      mb.textContent = a.muted ? 'MUTE' : 'ON';
    }
  });

  // Tab 2: PNGTuber
  document.getElementById('btnModeCam').classList.toggle('active', s.camMode === 0);
  document.getElementById('btnModePng').classList.toggle('active', s.camMode === 1);
  document.querySelectorAll('.emo-btn').forEach(b => {
    b.classList.toggle('active', parseInt(b.dataset.emo, 10) === (s.emotion || 0));
  });
  const pp = s.png || {};
  PNG_PARAMS.forEach(p => {
    if (draggingKeys.has('png:' + p.key)) return;
    const sl = document.getElementById('ps_' + p.key);
    const val = document.getElementById('pv_' + p.key);
    if (sl && pp[p.key] !== undefined) {
      sl.value = pp[p.key];
      val.textContent = Number(pp[p.key]).toFixed(p.dec) + p.unit;
    }
  });
}

let pollBusy = false;
async function poll() {
  if (pollBusy) return;
  pollBusy = true;
  const ctrl = new AbortController();
  const tmr = setTimeout(() => ctrl.abort(), 1800);
  try {
    const res = await fetch('/api/state', { cache: 'no-store', signal: ctrl.signal });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();
    document.getElementById('offBanner').classList.remove('show');
    renderState(data);
  } catch (e) {
    document.getElementById('offBanner').classList.add('show');
  } finally {
    clearTimeout(tmr);
    pollBusy = false;
  }
}
poll();
setInterval(poll, 300);
</script>
</body>
</html>
)UBIQUE_JS";

// ============================================================================
//  Lightweight Native QR Code Generator (Version 2 & 3, Byte Mode, ECC-L)
// ============================================================================
static uint8_t gfMul(uint8_t a, uint8_t b)
{
    uint8_t p = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) p ^= a;
        bool hi = (a & 0x80) != 0;
        a <<= 1;
        if (hi) a ^= 0x1D; // primitive 0x11D
        b >>= 1;
    }
    return p;
}

static std::vector<uint8_t> rsComputeEcc(const std::vector<uint8_t> &data, int ecCount)
{
    std::vector<uint8_t> gen = {1};
    uint8_t root = 1;
    for (int i = 0; i < ecCount; i++) {
        std::vector<uint8_t> next(gen.size() + 1, 0);
        for (size_t j = 0; j < gen.size(); j++) {
            next[j] ^= gen[j];
            next[j + 1] ^= gfMul(gen[j], root);
        }
        gen = std::move(next);
        root = gfMul(root, 2);
    }

    std::vector<uint8_t> ecc(ecCount, 0);
    for (uint8_t b : data) {
        uint8_t factor = b ^ ecc[0];
        ecc.erase(ecc.begin());
        ecc.push_back(0);
        for (int i = 0; i < ecCount; i++) {
            ecc[i] ^= gfMul(gen[i + 1], factor);
        }
    }
    return ecc;
}

std::vector<std::vector<bool>> encodeQrMatrix(const QString &text)
{
    QByteArray utf8 = text.toUtf8();
    int len = (int)utf8.size();
    if (len <= 0 || len > 53) return {};

    // Pick Version 2 (25x25, 34 data / 10 ecc, cap 32 bytes) or Version 3 (29x29, 55 data / 15 ecc, cap 53 bytes)
    const int ver = (len <= 32) ? 2 : 3;
    const int sz = 17 + 4 * ver;
    const int dataCap = (ver == 2) ? 34 : 55;
    const int ecCount = (ver == 2) ? 10 : 15;
    const int alignPos = (ver == 2) ? 18 : 22;

    // 1. Encode Byte-mode bitstream: 0100 (4b) + len (8b) + bytes + 0000 terminator + pad bytes
    std::vector<uint8_t> bits;
    auto pushBits = [&](uint32_t v, int n) {
        for (int i = n - 1; i >= 0; i--) bits.push_back((v >> i) & 1);
    };
    pushBits(0b0100, 4);
    pushBits((uint32_t)len, 8);
    for (int i = 0; i < len; i++) pushBits((uint8_t)utf8[i], 8);
    int maxBits = dataCap * 8;
    for (int i = 0; i < 4 && (int)bits.size() < maxBits; i++) bits.push_back(0);
    while (bits.size() % 8 != 0) bits.push_back(0);

    std::vector<uint8_t> codewords;
    for (size_t i = 0; i < bits.size(); i += 8) {
        uint8_t b = 0;
        for (int j = 0; j < 8; j++) b = (uint8_t)((b << 1) | bits[i + j]);
        codewords.push_back(b);
    }
    const uint8_t padBytes[2] = {0xEC, 0x11};
    int pi = 0;
    while ((int)codewords.size() < dataCap) {
        codewords.push_back(padBytes[pi++ & 1]);
    }

    auto ecc = rsComputeEcc(codewords, ecCount);
    codewords.insert(codewords.end(), ecc.begin(), ecc.end());

    // 2. Build QR module grid
    std::vector<std::vector<bool>> mat(sz, std::vector<bool>(sz, false));
    std::vector<std::vector<bool>> isFunc(sz, std::vector<bool>(sz, false));

    auto setFunc = [&](int r, int c, bool dark) {
        if (r >= 0 && r < sz && c >= 0 && c < sz) {
            mat[r][c] = dark;
            isFunc[r][c] = true;
        }
    };

    auto drawFinder = [&](int r0, int c0) {
        for (int dr = -1; dr <= 7; dr++) {
            for (int dc = -1; dc <= 7; dc++) {
                int r = r0 + dr, c = c0 + dc;
                if (r < 0 || r >= sz || c < 0 || c >= sz) continue;
                bool dark = (dr >= 0 && dr <= 6 && dc >= 0 && dc <= 6) &&
                            (dr == 0 || dr == 6 || dc == 0 || dc == 6 ||
                             (dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4));
                setFunc(r, c, dark);
            }
        }
    };

    drawFinder(0, 0);
    drawFinder(0, sz - 7);
    drawFinder(sz - 7, 0);

    // Alignment pattern
    for (int dr = -2; dr <= 2; dr++) {
        for (int dc = -2; dc <= 2; dc++) {
            bool dark = (std::max(std::abs(dr), std::abs(dc)) != 1);
            setFunc(alignPos + dr, alignPos + dc, dark);
        }
    }

    // Timing patterns
    for (int i = 8; i < sz - 8; i++) {
        if (!isFunc[6][i]) setFunc(6, i, (i % 2) == 0);
        if (!isFunc[i][6]) setFunc(i, 6, (i % 2) == 0);
    }

    // Reserve format info + dark module
    for (int i = 0; i <= 8; i++) {
        if (!isFunc[8][i]) setFunc(8, i, false);
        if (!isFunc[i][8]) setFunc(i, 8, false);
    }
    for (int i = sz - 8; i < sz; i++) {
        setFunc(8, i, false);
        setFunc(i, 8, false);
    }
    setFunc(sz - 8, 8, true); // Dark module

    // 3. Place data + ECC bits in standard zig-zag with Mask 0: (r + c) % 2 == 0
    std::vector<uint8_t> allBits;
    allBits.reserve(codewords.size() * 8);
    for (uint8_t cw : codewords) {
        for (int i = 7; i >= 0; i--) allBits.push_back((cw >> i) & 1);
    }

    size_t bitIdx = 0;
    bool upward = true;
    for (int col = sz - 1; col >= 1; col -= 2) {
        if (col == 6) col--; // skip vertical timing column
        for (int step = 0; step < sz; step++) {
            int r = upward ? (sz - 1 - step) : step;
            for (int dx = 0; dx < 2; dx++) {
                int c = col - dx;
                if (isFunc[r][c]) continue;
                bool bit = (bitIdx < allBits.size()) ? (allBits[bitIdx++] != 0) : false;
                if (((r + c) & 1) == 0) bit = !bit; // Mask 0
                mat[r][c] = bit;
            }
        }
        upward = !upward;
    }

    // 4. Write standard Format Info for ECC-L (01) + Mask 0 (000) = 0x77C4 (MSB first: bit 14..0)
    const uint16_t fmt = 0x77C4;
    auto fmtBit = [fmt](int i) { return ((fmt >> i) & 1) != 0; };
    const int r1[15] = {8, 8, 8, 8, 8, 8, 8, 8, 7, 5, 4, 3, 2, 1, 0};
    const int c1[15] = {0, 1, 2, 3, 4, 5, 7, 8, 8, 8, 8, 8, 8, 8, 8};
    for (int i = 0; i < 15; i++) {
        mat[r1[i]][c1[i]] = fmtBit(14 - i);
    }
    for (int i = 0; i < 7; i++) mat[sz - 1 - i][8] = fmtBit(14 - i);
    for (int i = 0; i < 8; i++) mat[8][sz - 8 + i] = fmtBit(7 - i);

    return mat;
}

// ============================================================================
//  Embedded WinSock2 HTTP/1.1 Server
// ============================================================================
class RemoteServer {
public:
    ~RemoteServer() { stop(); }

    void setActionHandler(ActionHandler h)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handler = std::move(h);
    }

    void setStateJson(const QByteArray &json)
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        m_stateJson = json.toStdString();
    }

    void start(int port)
    {
        port = std::clamp(port, 1024, 65535);
        if (m_running.load() && m_port == port) return;
        stop();
        m_port = port;
        m_running.store(true);
        m_thread = std::thread([this, port]() { serverLoop(port); });
    }

    void stop()
    {
        m_running.store(false);
        if (m_thread.joinable()) m_thread.join();
        // Wait for active client handlers to finish BEFORE WSACleanup() so Winsock isn't torn down mid-send
        for (int i = 0; i < 100 && m_activeClients.load() > 0; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
#ifdef _WIN32
        if (m_wsaStarted.exchange(false)) {
            WSACleanup();
        }
#endif
        m_listening.store(false);
    }

    bool isRunning() const { return m_running.load() && m_listening.load(); }

    bool hasRecentClient(int withinSeconds) const
    {
        qint64 last = m_lastClientMs.load();
        if (last == 0) return false;
        return (QDateTime::currentMSecsSinceEpoch() - last) <= (qint64)withinSeconds * 1000LL;
    }

    void touchClient()
    {
        m_lastClientMs.store(QDateTime::currentMSecsSinceEpoch());
    }

    QString detectLanIp() const
    {
#ifdef _WIN32
        WSADATA wsa;
        bool wsaOk = (WSAStartup(MAKEWORD(2, 2), &wsa) == 0);
        char host[256] = {0};
        QString best;
        if (gethostname(host, sizeof(host) - 1) == 0) {
            addrinfo hints{};
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            addrinfo *res = nullptr;
            if (getaddrinfo(host, nullptr, &hints, &res) == 0 && res) {
                for (addrinfo *p = res; p; p = p->ai_next) {
                    auto *sa = reinterpret_cast<sockaddr_in *>(p->ai_addr);
                    char ipBuf[INET_ADDRSTRLEN] = {0};
                    if (inet_ntop(AF_INET, &sa->sin_addr, ipBuf, sizeof(ipBuf))) {
                        QString ip = QString::fromLatin1(ipBuf);
                        if (ip.startsWith("192.168.")) { best = ip; break; }
                        if (ip.startsWith("10.") && best.isEmpty()) best = ip;
                        if (ip.startsWith("172.") && best.isEmpty()) best = ip;
                    }
                }
                freeaddrinfo(res);
            }
        }
        if (wsaOk) WSACleanup();
        if (!best.isEmpty()) return best;
#endif
        return "127.0.0.1";
    }

private:
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_listening{false};
    std::atomic<bool> m_wsaStarted{false};
    std::atomic<int> m_activeClients{0};
    std::atomic<qint64> m_lastClientMs{0};
    int m_port = 7842;
    std::thread m_thread;
    std::mutex m_mutex;
    ActionHandler m_handler;
    std::mutex m_stateMutex;
    std::string m_stateJson = "{}";

    void handleClient(uintptr_t clientSock)
    {
#ifdef _WIN32
        SOCKET c = static_cast<SOCKET>(clientSock);
        DWORD tv = 700;
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
        setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, (const char *)&tv, sizeof(tv));

        std::string req;
        char buf[4096];
        size_t headerEnd = std::string::npos;
        size_t contentLen = 0;

        while (req.size() < 65536) {
            int n = recv(c, buf, sizeof(buf), 0);
            if (n <= 0) break;
            req.append(buf, n);
            if (headerEnd == std::string::npos) {
                headerEnd = req.find("\r\n\r\n");
                if (headerEnd != std::string::npos) {
                    std::string hdrs = req.substr(0, headerEnd);
                    std::string lower = hdrs;
                    std::transform(lower.begin(), lower.end(), lower.begin(),
                                   [](unsigned char ch) { return (char)std::tolower(ch); });
                    size_t cl = lower.find("content-length:");
                    if (cl != std::string::npos) {
                        contentLen = (size_t)std::strtoul(lower.c_str() + cl + 15, nullptr, 10);
                    }
                }
            }
            if (headerEnd != std::string::npos && req.size() >= headerEnd + 4 + contentLen) break;
        }

        if (headerEnd == std::string::npos) {
            closesocket(c);
            return;
        }

        size_t firstLineEnd = req.find("\r\n");
        std::string reqLine = req.substr(0, firstLineEnd);
        std::string method, path;
        size_t sp1 = reqLine.find(' ');
        if (sp1 != std::string::npos) {
            method = reqLine.substr(0, sp1);
            size_t sp2 = reqLine.find(' ', sp1 + 1);
            if (sp2 != std::string::npos) path = reqLine.substr(sp1 + 1, sp2 - sp1 - 1);
        }
        size_t qpos = path.find('?');
        if (qpos != std::string::npos) path = path.substr(0, qpos);

        auto sendResp = [&](const char *status, const char *ctype, const std::string &body) {
            std::string hdr =
                std::string("HTTP/1.1 ") + status + "\r\n"
                "Content-Type: " + ctype + "\r\n"
                "Content-Length: " + std::to_string(body.size()) + "\r\n"
                "Cache-Control: no-store\r\n"
                "Access-Control-Allow-Origin: *\r\n"
                "Access-Control-Allow-Private-Network: true\r\n"
                "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
                "Access-Control-Allow-Headers: Content-Type\r\n"
                "Connection: close\r\n\r\n";
            send(c, hdr.c_str(), (int)hdr.size(), 0);
            if (!body.empty()) {
                size_t sent = 0;
                while (sent < body.size()) {
                    int k = send(c, body.data() + sent, (int)(body.size() - sent), 0);
                    if (k <= 0) break;
                    sent += (size_t)k;
                }
            }
        };

        if (method == "OPTIONS") {
            sendResp("204 No Content", "text/plain", "");
        } else if (method == "GET" && (path == "/" || path == "/index.html")) {
            sendResp("200 OK", "text/html; charset=utf-8",
                     std::string(REMOTE_HTML_CSS) + REMOTE_HTML_BODY + REMOTE_HTML_SCRIPT);
        } else if (method == "GET" && path == "/api/state") {
            touchClient();
            std::string snap;
            {
                std::lock_guard<std::mutex> lock(m_stateMutex);
                snap = m_stateJson;
            }
            sendResp("200 OK", "application/json; charset=utf-8", snap);
        } else if (method == "GET" && path.rfind("/api/scene-chat", 0) == 0) {
            QByteArray chatJson = UbiqueHud::getSceneChatJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(chatJson.constData(), (size_t)chatJson.size()));
        } else if (method == "GET" && path.rfind("/api/scene-emotes", 0) == 0) {
            QByteArray emJson = UbiqueHud::getSceneEmotesJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(emJson.constData(), (size_t)emJson.size()));
        } else if (method == "GET" && path.rfind("/api/chat", 0) == 0) {
            QByteArray chatJson = UbiqueHud::getRecentChatJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(chatJson.constData(), (size_t)chatJson.size()));
        } else if (method == "GET" && path.rfind("/scenes/bg/", 0) == 0) {
            std::string slotStd = path.substr(11);
            size_t qpos = slotStd.find('?');
            if (qpos != std::string::npos) slotStd.resize(qpos);
            QString slot = QString::fromStdString(slotStd);
            QString bgPath = UbiqueScenes::getCustomBgPath(slot);
            QFile bf(bgPath);
            if (!bgPath.isEmpty() && bf.open(QIODevice::ReadOnly)) {
                QByteArray data = bf.readAll();
                bf.close();
                QString ext = QFileInfo(bgPath).suffix().toLower();
                const char *mime = "application/octet-stream";
                if (ext == "png") mime = "image/png";
                else if (ext == "jpg" || ext == "jpeg") mime = "image/jpeg";
                else if (ext == "webp") mime = "image/webp";
                else if (ext == "gif") mime = "image/gif";
                else if (ext == "mp4") mime = "video/mp4";
                else if (ext == "webm") mime = "video/webm";
                sendResp("200 OK", mime, std::string(data.constData(), (size_t)data.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Not Found");
            }
        } else if (method == "GET" && path == "/toybox") {
            QByteArray html = UbiqueScenes::getToyboxHtml();
            sendResp("200 OK", "text/html; charset=utf-8",
                     std::string(html.constData(), (size_t)html.size()));
        } else if (method == "GET" && path == "/toybox/creamy_keys.ogg") {
            char *modPath = obs_module_file("sounds/creamy_keys.ogg");
            QByteArray sndBytes;
            if (modPath) {
                QFile sf(QString::fromUtf8(modPath));
                if (sf.open(QIODevice::ReadOnly)) {
                    sndBytes = sf.readAll();
                    sf.close();
                }
                bfree(modPath);
            }
            if (!sndBytes.isEmpty()) {
                sendResp("200 OK", "audio/ogg",
                         std::string(sndBytes.constData(), (size_t)sndBytes.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Sound pack not found");
            }
        } else if (method == "GET" && path == "/api/toybox-config") {
            QByteArray cfgJson = UbiqueScenes::getToyboxConfigJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(cfgJson.constData(), (size_t)cfgJson.size()));
        } else if (method == "GET" && path.rfind("/fonts/", 0) == 0) {
            std::string fname = path.substr(7);
            bool allowed = (fname == "Inter.ttf" || fname == "Unbounded.ttf" ||
                            fname == "RussoOne.ttf" || fname == "BalsamiqSans.ttf" ||
                            fname == "DelaGothicOne.ttf");
            QByteArray fontBytes;
            if (allowed) {
                std::string rel = "fonts/" + fname;
                char *mp = obs_module_file(rel.c_str());
                if (mp) {
                    QFile ff(QString::fromUtf8(mp));
                    if (ff.open(QIODevice::ReadOnly)) {
                        fontBytes = ff.readAll();
                        ff.close();
                    }
                    bfree(mp);
                }
            }
            if (!fontBytes.isEmpty()) {
                sendResp("200 OK", "font/ttf", std::string(fontBytes.constData(), (size_t)fontBytes.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Font not found");
            }
        } else if (method == "GET" && path == "/input-overlay") {
            QByteArray html = UbiqueInput::getOverlayHtml();
            sendResp("200 OK", "text/html; charset=utf-8",
                     std::string(html.constData(), (size_t)html.size()));
        } else if (method == "GET" && path == "/api/input-state") {
            QByteArray stJson = UbiqueInput::getLiveStateJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(stJson.constData(), (size_t)stJson.size()));
        } else if (method == "GET" && path.rfind("/input-pack/", 0) == 0) {
            std::string fname = path.substr(12);
            bool safe = !fname.empty() && fname.size() <= 32 && fname.find("..") == std::string::npos &&
                        fname.find('/') == std::string::npos && fname.find('\\') == std::string::npos &&
                        fname.find(':') == std::string::npos;
            QByteArray pngBytes;
            if (safe) {
                std::string rel = "input_pack/" + fname;
                char *mp = obs_module_file(rel.c_str());
                if (mp) {
                    QFile pf(QString::fromUtf8(mp));
                    if (pf.open(QIODevice::ReadOnly)) {
                        pngBytes = pf.readAll();
                        pf.close();
                    }
                    bfree(mp);
                }
            }
            if (!pngBytes.isEmpty()) {
                sendResp("200 OK", "image/png", std::string(pngBytes.constData(), (size_t)pngBytes.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Input sprite not found");
            }
        } else if (method == "GET" && path == "/fishing") {
            QByteArray html = UbiqueFishing::getFishingHtml();
            sendResp("200 OK", "text/html; charset=utf-8",
                     std::string(html.constData(), (size_t)html.size()));
        } else if (method == "GET" && path == "/api/fishing-state") {
            QByteArray stJson = UbiqueFishing::getStateJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(stJson.constData(), (size_t)stJson.size()));
        } else if (method == "GET" && path == "/api/fishing-loot") {
            QByteArray ltJson = UbiqueFishing::getLootJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(ltJson.constData(), (size_t)ltJson.size()));
        } else if (method == "GET" && path.rfind("/fishing/custom/", 0) == 0) {
            std::string fname = path.substr(16);
            bool safe = !fname.empty() && fname.size() <= 64 && fname.find("..") == std::string::npos &&
                        fname.find('/') == std::string::npos && fname.find('\\') == std::string::npos;
            QByteArray imgBytes;
            const char *mime = "image/png";
            if (safe) {
                QString fp = QDir(UbiqueFishing::getCustomLootDir()).filePath(QString::fromStdString(fname));
                QFile pf(fp);
                if (pf.open(QIODevice::ReadOnly)) {
                    imgBytes = pf.readAll();
                    pf.close();
                    QString ext = QFileInfo(fp).suffix().toLower();
                    if (ext == "jpg" || ext == "jpeg") mime = "image/jpeg";
                    else if (ext == "webp") mime = "image/webp";
                    else if (ext == "gif") mime = "image/gif";
                }
            }
            if (!imgBytes.isEmpty()) {
                sendResp("200 OK", mime, std::string(imgBytes.constData(), (size_t)imgBytes.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Custom loot image not found");
            }
        } else if (method == "GET" && path.rfind("/fishing/assets/", 0) == 0) {
            std::string fname = path.substr(16);
            bool safe = !fname.empty() && fname.size() <= 40 && fname.find("..") == std::string::npos &&
                        fname.find('/') == std::string::npos && fname.find('\\') == std::string::npos;
            QByteArray pngBytes;
            if (safe) {
                std::string rel = "fishing/" + fname;
                char *mp = obs_module_file(rel.c_str());
                if (mp) {
                    QFile pf(QString::fromUtf8(mp));
                    if (pf.open(QIODevice::ReadOnly)) {
                        pngBytes = pf.readAll();
                        pf.close();
                    }
                    bfree(mp);
                }
            }
            if (!pngBytes.isEmpty()) {
                sendResp("200 OK", "image/png",
                         std::string(pngBytes.constData(), (size_t)pngBytes.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Fishing asset not found");
            }
        } else if (method == "GET" && path == "/scenes/react.html") {
            QByteArray html = UbiqueScenes::getReactHtml();
            sendResp("200 OK", "text/html; charset=utf-8",
                     std::string(html.constData(), (size_t)html.size()));
        } else if (method == "GET" && path == "/api/react-config") {
            QByteArray j = UbiqueScenes::getReactConfigJson();
            sendResp("200 OK", "application/json; charset=utf-8",
                     std::string(j.constData(), (size_t)j.size()));
        } else if (method == "GET" && (path == "/scenes/chatting.html" || path == "/scenes/starting.html" ||
                                       path == "/scenes/brb.html" || path == "/scenes/ending.html")) {
            QString fname = QString::fromStdString(path.substr(8));
            QFile hf(QDir(UbiqueScenes::getOutputDir()).filePath(fname));
            if (hf.open(QIODevice::ReadOnly)) {
                QByteArray data = hf.readAll();
                hf.close();
                sendResp("200 OK", "text/html; charset=utf-8",
                         std::string(data.constData(), (size_t)data.size()));
            } else {
                sendResp("404 Not Found", "text/plain", "Scene file not generated yet");
            }
        } else if (method == "POST" && path == "/api/action") {
            touchClient();
            std::string body = req.substr(headerEnd + 4, contentLen);
            QJsonDocument doc = QJsonDocument::fromJson(QByteArray(body.data(), (int)body.size()));
            if (doc.isObject()) {
                QJsonObject obj = doc.object();
                ActionHandler h;
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    h = m_handler;
                }
                if (h && qApp) {
                    QMetaObject::invokeMethod(qApp, [h, obj]() { h(obj); }, Qt::QueuedConnection);
                }
                sendResp("200 OK", "application/json; charset=utf-8", "{\"ok\":true}");
            } else {
                sendResp("400 Bad Request", "application/json", "{\"ok\":false}");
            }
        } else {
            sendResp("404 Not Found", "text/plain", "Not Found");
        }

        closesocket(c);
#endif
    }

    void serverLoop(int port)
    {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return;
        m_wsaStarted.store(true);

        SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (srv == INVALID_SOCKET) {
            WSACleanup();
            return;
        }

        int opt = 1;
        setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons((u_short)port);

        if (bind(srv, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 ||
            listen(srv, 16) != 0) {
            closesocket(srv);
            WSACleanup();
            return;
        }

        m_listening.store(true);

        while (m_running.load()) {
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(srv, &fds);
            timeval tv{0, 150000}; // 150ms poll so shutdown is instant
            int ready = select(0, &fds, nullptr, nullptr, &tv);
            if (ready > 0 && FD_ISSET(srv, &fds)) {
                SOCKET client = accept(srv, nullptr, nullptr);
                if (client != INVALID_SOCKET) {
                    if (m_activeClients.load() < 16) {
                        m_activeClients.fetch_add(1);
                        uintptr_t cs = static_cast<uintptr_t>(client);
                        std::thread([this, cs]() {
                            handleClient(cs);
                            m_activeClients.fetch_sub(1);
                        }).detach();
                    } else {
                        handleClient(static_cast<uintptr_t>(client));
                    }
                }
            }
        }

        m_listening.store(false);
        closesocket(srv);
#endif
    }
};

static RemoteServer g_srv;
static Config g_cfg;
static bool g_inited = false;

static void loadCfg()
{
    QSettings prefs("UbiqueStudio", "UbiqueCam");
    g_cfg.enabled = prefs.value("remoteEnabled", false).toBool();
    g_cfg.port = std::clamp(prefs.value("remotePort", 7842).toInt(), 1024, 65535);
}

static void saveCfg()
{
    QSettings prefs("UbiqueStudio", "UbiqueCam");
    prefs.setValue("remoteEnabled", g_cfg.enabled);
    prefs.setValue("remotePort", g_cfg.port);
}

void init(ActionHandler onAction)
{
    g_srv.setActionHandler(std::move(onAction));
    if (g_inited) return;
    g_inited = true;
    loadCfg();
    if (g_cfg.enabled) g_srv.start(g_cfg.port);
}

void shutdown()
{
    g_srv.stop();
    g_inited = false;
}

Config getConfig()
{
    if (!g_inited) loadCfg();
    return g_cfg;
}

void applyConfig(const Config &cfg)
{
    g_cfg = cfg;
    g_cfg.port = std::clamp(g_cfg.port, 1024, 65535);
    saveCfg();
    if (g_cfg.enabled) g_srv.start(g_cfg.port);
    else g_srv.stop();
}

bool isRunning()
{
    return g_srv.isRunning();
}

bool hasRecentClient(int withinSeconds)
{
    return g_srv.hasRecentClient(withinSeconds);
}

QString getAccessUrl()
{
    return QString("http://%1:%2").arg(g_srv.detectLanIp()).arg(g_cfg.port);
}

void publishStateJson(const QByteArray &utf8Json)
{
    g_srv.setStateJson(utf8Json);
}

} // namespace UbiqueRemote
