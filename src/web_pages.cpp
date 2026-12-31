#include "web_pages.h"

// ======================================================
//  ТЕМА «ТЕРМИНАЛ»: чёрно-белый консольный стиль (override)
// ======================================================
const char TERMINAL_CSS[] PROGMEM = R"rawliteral(
body.terminal { background:#000; color:#d8d8d8; font-family:'Cascadia Mono',Consolas,'Courier New',monospace; }
body.terminal .container { background:#000; border:1px solid #888; border-radius:0; box-shadow:none; }
body.terminal h1 { color:#fff; border-bottom:1px solid #666; letter-spacing:1px; }
body.terminal .statusbar,body.terminal .info-label,body.terminal .sensor-item .status,body.terminal .plimits,body.terminal .ota-message,body.terminal .footer { color:#999; }
body.terminal .hint { color:#999 !important; }
body.terminal .badge { border-radius:0; }
body.terminal .badge.ok { background:#fff; color:#000; }
body.terminal .badge.warn { background:#000; color:#999; border:1px solid #666; }
body.terminal .alarms { background:#000; border:1px solid #fff; color:#fff; border-radius:0; font-weight:bold; }
body.terminal .bypass-banner { background:#fff; color:#000; border-radius:0; }
body.terminal .row.bypass-on { background:#000; border:1px solid #fff; }
body.terminal .row.bypass-on label { color:#fff; }
body.terminal .sensor-item,body.terminal .fan-control,body.terminal .proc-card,body.terminal .relay-item,body.terminal .info-item,body.terminal .ota-section,body.terminal .group { background:#000; border:1px solid #777; border-radius:0; box-shadow:none; }
body.terminal .sensor-item.off { border-color:#555; }
body.terminal .relay-item { border-color:#555; }
body.terminal .relay-item.on { background:#151515; border-color:#fff; }
body.terminal .sensor-item .name,body.terminal .proc-card .pname,body.terminal .relay-item .rname,body.terminal .group h2,body.terminal .ota-section h3 { color:#fff; }
body.terminal .sensor-item .value,body.terminal .info-value { color:#fff; }
body.terminal .fan-bar { background:#222; border-radius:0; }
body.terminal .fan-bar-fill { background:#ddd; }
body.terminal input[type=range] { accent-color:#ddd; }
body.terminal .mode-btn { background:#000; border:1px solid #777; color:#aaa; border-radius:0; font-family:inherit; }
body.terminal .mode-btn.active { background:#fff; color:#000; border-color:#fff; }
body.terminal .proc-card button,body.terminal .relay-item button { background:#000; border:1px solid #999; color:#ddd; border-radius:0; font-family:inherit; }
body.terminal .pblock { color:#fff; font-weight:bold; }
body.terminal .encoder-container { background:#000; border:2px dashed #999; border-radius:50%; box-shadow:none; }
body.terminal .encoder-ticks { border-color:#444; }
body.terminal .encoder-indicator { background:linear-gradient(#fff,#fff0); }
body.terminal .encoder-btn { background:#000; border:1px solid #999; color:#ddd; border-radius:50%; font-family:inherit; }
body.terminal .encoder-btn.pressed { background:#fff; color:#000; border-color:#fff; }
body.terminal .ota-btn { background:#fff; color:#000; border-radius:0; font-family:inherit; }
body.terminal .ota-progress { background:#222; border-radius:0; }
body.terminal .ota-progress-bar { background:#ddd; }
body.terminal .footer a { color:#fff; }
body.terminal .footer button { background:#000; border:1px solid #999; color:#ddd; border-radius:0; font-family:inherit; }
body.terminal .footer button.secondary { background:#000; border:1px solid #999; color:#ddd; }
body.terminal .row label { color:#ccc; }
body.terminal .row input[type=text],body.terminal .row input[type=password],body.terminal .row input[type=number],body.terminal .row select { background:#000; border:1px solid #777; color:#fff; border-radius:0; font-family:inherit; }
body.terminal .row input[type=checkbox] { accent-color:#fff; }
body.terminal .btns button { background:#fff; color:#000; border-radius:0; font-family:inherit; }
body.terminal .btns button.secondary { background:#000; color:#ddd; border:1px solid #999; }
body.terminal .btns button.danger { background:#000; color:#fff; border:1px solid #fff; }
body.terminal .testbtn { background:#000; border:1px solid #999; color:#ddd; border-radius:0; font-family:inherit; }
body.terminal #toast { background:#fff; color:#000; border-radius:0; }
body.terminal a.back { color:#fff; }
body.terminal .em { display:none; }
body.terminal .asc { display:inline; }
body.terminal .container,body.terminal .alarms,body.terminal .sensor-item,body.terminal .fan-control,body.terminal .proc-card,body.terminal .relay-item,body.terminal .info-item,body.terminal .ota-section,body.terminal .group { border:12px solid transparent; border-image:url("data:image/svg+xml,%3Csvg%20xmlns='http://www.w3.org/2000/svg'%20width='36'%20height='36'%3E%3Cg%20fill='%23999'%20font-family='monospace'%20font-size='12'%3E%3Ctext%20x='2'%20y='10'%3E+%3C/text%3E%3Ctext%20x='14'%20y='10'%3E-%3C/text%3E%3Ctext%20x='26'%20y='10'%3E+%3C/text%3E%3Ctext%20x='2'%20y='22'%3E|%3C/text%3E%3Ctext%20x='26'%20y='22'%3E|%3C/text%3E%3Ctext%20x='2'%20y='34'%3E+%3C/text%3E%3Ctext%20x='14'%20y='34'%3E-%3C/text%3E%3Ctext%20x='26'%20y='34'%3E+%3C/text%3E%3C/g%3E%3C/svg%3E") 12 round; }
body.terminal .sensor-item.off .value { color:#666; }
body.terminal .relay-item.on { background:#151515; }
body.terminal .hist-card { background:#000; border:12px solid transparent; border-image:url("data:image/svg+xml,%3Csvg%20xmlns='http://www.w3.org/2000/svg'%20width='36'%20height='36'%3E%3Cg%20fill='%23999'%20font-family='monospace'%20font-size='12'%3E%3Ctext%20x='2'%20y='10'%3E+%3C/text%3E%3Ctext%20x='14'%20y='10'%3E-%3C/text%3E%3Ctext%20x='26'%20y='10'%3E+%3C/text%3E%3Ctext%20x='2'%20y='22'%3E|%3C/text%3E%3Ctext%20x='26'%20y='22'%3E|%3C/text%3E%3Ctext%20x='2'%20y='34'%3E+%3C/text%3E%3Ctext%20x='14'%20y='34'%3E-%3C/text%3E%3Ctext%20x='26'%20y='34'%3E+%3C/text%3E%3C/g%3E%3C/svg%3E") 12 round; border-radius:0; }
body.terminal .hist-sup { stroke:#fff; }
body.terminal .hist-out { stroke:#888; stroke-dasharray:4 3; }
body.terminal .hist-grid { stroke:#333; }
body.terminal .hist-lbl { fill:#999; }
body.terminal .lg-sup { color:#fff; }
body.terminal .lg-out { color:#888; }
body.terminal .sched-row { background:#000; border:1px solid #777; border-radius:0; }
body.terminal .sched-row input,body.terminal .sched-row select { background:#000; border:1px solid #777; color:#fff; border-radius:0; font-family:inherit; }
body.terminal .log-table td,body.terminal .log-table th { border-color:#444; color:#d8d8d8; }
body.terminal .log-ERR { color:#fff; font-weight:bold; }
body.terminal .log-WARN { color:#ccc; }
)rawliteral";

// ======================================================
//  ТЕМА «СВЕТЛАЯ»: светлый фон для дневного использования
// ======================================================
const char LIGHT_CSS[] PROGMEM = R"rawliteral(
body.light { background:#f0f2f5; color:#1a1a1a; font-family:'Segoe UI',Arial,sans-serif; }
body.light .container { background:#fff; border:1px solid #ddd; border-radius:12px; box-shadow:0 2px 12px rgba(0,0,0,0.1); }
body.light h1 { color:#1a1a1a; border-bottom:2px solid #e0e0e0; }
body.light .statusbar,body.light .info-label,body.light .sensor-item .status,body.light .plimits,body.light .ota-message,body.light .footer { color:#666; }
body.light .hint { color:#888 !important; }
body.light .badge { border-radius:6px; }
body.light .badge.ok { background:#e8f5e9; color:#2e7d32; }
body.light .badge.warn { background:#fff3e0; color:#e65100; }
body.light .alarms { background:#ffebee; border:1px solid #ef9a9a; color:#c62828; border-radius:8px; }
body.light .bypass-banner { background:#ff7043; color:#fff; border-radius:8px; }
body.light .row.bypass-on { background:#ffebee; border:1px solid #ef9a9a; }
body.light .row.bypass-on label { color:#c62828; }
body.light .sensor-item,body.light .fan-control,body.light .proc-card,body.light .relay-item,body.light .info-item,body.light .ota-section,body.light .group { background:#fafafa; border:1px solid #e0e0e0; border-radius:8px; }
body.light .sensor-item.off { border-color:#ccc; }
body.light .relay-item { border-color:#e0e0e0; }
body.light .relay-item.on { background:#e8f5e9; border-color:#66bb6a; }
body.light .sensor-item .name,body.light .proc-card .pname,body.light .relay-item .rname,body.light .group h2,body.light .ota-section h3 { color:#333; }
body.light .sensor-item .value,body.light .info-value { color:#1a1a1a; }
body.light .fan-bar { background:#e0e0e0; border-radius:9px; }
body.light .fan-bar-fill { background:#4caf50; }
body.light input[type=range] { accent-color:#4caf50; }
body.light .mode-btn { background:#fff; border:1px solid #ccc; color:#666; border-radius:8px; }
body.light .mode-btn.active { background:#4caf50; color:#fff; border-color:#4caf50; }
body.light .proc-card button,body.light .relay-item button { background:#e3f2fd; border:1px solid #90caf9; color:#1565c0; border-radius:6px; }
body.light .pblock { color:#c62828; }
body.light .encoder-container { background:#fff; border:2px solid #ccc; border-radius:50%; }
body.light .encoder-ticks { border-color:#ddd; }
body.light .encoder-indicator { background:linear-gradient(#4caf50,#4caf5000); }
body.light .encoder-btn { background:#fff; border:1px solid #ccc; color:#666; border-radius:50%; }
body.light .encoder-btn.pressed { background:#4caf50; color:#fff; border-color:#4caf50; }
body.light .ota-btn { background:#4caf50; color:#fff; border-radius:8px; }
body.light .ota-progress { background:#e0e0e0; border-radius:5px; }
body.light .ota-progress-bar { background:#4caf50; }
body.light .footer a { color:#1565c0; }
body.light .footer button { background:#fff; border:1px solid #ccc; color:#666; border-radius:6px; }
body.light .footer button.secondary { background:#f5f5f5; color:#333; border:1px solid #ccc; }
body.light .row label { color:#444; }
body.light .row input[type=text],body.light .row input[type=password],body.light .row input[type=number],body.light .row select { background:#fff; border:1px solid #ccc; color:#1a1a1a; border-radius:6px; }
body.light .row input[type=checkbox] { accent-color:#4caf50; }
body.light .btns button { background:#4caf50; color:#fff; border-radius:8px; }
body.light .btns button.secondary { background:#f5f5f5; color:#333; border:1px solid #ccc; }
body.light .btns button.danger { background:#ef5350; color:#fff; border-radius:8px; }
body.light .testbtn { background:#f5f5f5; border:1px solid #ccc; color:#666; border-radius:6px; }
body.light #toast { background:#4caf50; color:#fff; border-radius:8px; }
body.light a.back { color:#1565c0; }
body.light .em { display:inline; }
body.light .asc { display:none; }
body.light .hist-card { background:#fafafa; border:1px solid #e0e0e0; border-radius:8px; }
body.light .hist-sup { stroke:#4caf50; }
body.light .hist-out { stroke:#ff9800; stroke-dasharray:4 3; }
body.light .hist-grid { stroke:#e0e0e0; }
body.light .hist-lbl { fill:#888; }
body.light .lg-sup { color:#4caf50; }
body.light .lg-out { color:#ff9800; }
body.light .sched-row { background:#fff; border:1px solid #e0e0e0; border-radius:6px; }
body.light .sched-row input,body.light .sched-row select { background:#fff; border:1px solid #ccc; color:#1a1a1a; border-radius:6px; }
body.light .log-table td,body.light .log-table th { border-color:#e0e0e0; color:#333; }
body.light .log-ERR { color:#c62828; font-weight:bold; }
body.light .log-WARN { color:#e65100; }
)rawliteral";

// ======================================================
//  ТЕМА «ТЁМНАЯ СТЕКЛЯННАЯ»: мягкий тёмный фон, полупрозрачные панели
// ======================================================
const char DARK_CSS[] PROGMEM = R"rawliteral(
body.dark { background:radial-gradient(1200px 800px at 20% -10%, #1b2735 0%, #0d141d 55%, #0a0f16 100%); color:#d7e1ea; font-family:'Segoe UI',Arial,sans-serif; }
body.dark .container { background:rgba(30,41,54,0.72); backdrop-filter:blur(14px); -webkit-backdrop-filter:blur(14px); border:1px solid rgba(255,255,255,0.08); border-radius:18px; box-shadow:0 8px 32px rgba(0,0,0,0.45); }
body.dark h1 { color:#e8f0f7; border-bottom:1px solid rgba(255,255,255,0.12); }
body.dark .statusbar,body.dark .info-label,body.dark .sensor-item .status,body.dark .plimits,body.dark .ota-message,body.dark .footer,body.dark .season-line { color:#8fa1b3; }
body.dark .hint { color:#8fa1b3 !important; }
body.dark .badge { border-radius:8px; background:rgba(255,255,255,0.08); }
body.dark .badge.ok { background:rgba(94,214,158,0.18); color:#7adfa8; }
body.dark .badge.warn { background:rgba(240,160,80,0.16); color:#e8b173; }
body.dark .alarms { background:rgba(224,86,86,0.12); border:1px solid rgba(224,86,86,0.4); color:#e89b9b; border-radius:12px; }
body.dark .bypass-banner { background:rgba(224,120,60,0.22); color:#ffd9c4; border:1px solid rgba(224,120,60,0.55); border-radius:12px; }
body.dark .row.bypass-on { background:rgba(224,86,86,0.10); border:1px solid rgba(224,86,86,0.45); }
body.dark .row.bypass-on label { color:#e89b9b; }
body.dark .sensor-item,body.dark .fan-control,body.dark .proc-card,body.dark .relay-item,body.dark .info-item,body.dark .ota-section,body.dark .group,body.dark .hist-card { background:rgba(255,255,255,0.045); border:1px solid rgba(255,255,255,0.09); border-radius:14px; box-shadow:inset 0 1px 0 rgba(255,255,255,0.05); }
body.dark .sensor-item.off { opacity:0.55; }
body.dark .relay-item.on { background:rgba(94,214,158,0.10); border-color:rgba(94,214,158,0.4); }
body.dark .sensor-item .name,body.dark .proc-card .pname,body.dark .relay-item .rname,body.dark .group h2,body.dark .ota-section h3 { color:#a8c6e8; }
body.dark .sensor-item .value,body.dark .info-value { color:#f2f7fb; }
body.dark .fan-bar { background:rgba(255,255,255,0.08); }
body.dark .fan-bar-fill { background:linear-gradient(90deg,#4f8fd8,#67d4a4); }
body.dark input[type=range] { accent-color:#67d4a4; }
body.dark .mode-btn { background:rgba(255,255,255,0.05); border:1px solid rgba(255,255,255,0.12); color:#aebfd0; border-radius:10px; }
body.dark .mode-btn.active { background:rgba(103,212,164,0.18); border-color:rgba(103,212,164,0.6); color:#8fe6bf; }
body.dark .proc-card button,body.dark .relay-item button,body.dark .testbtn { background:rgba(120,170,230,0.12); border:1px solid rgba(120,170,230,0.35); color:#b9d4f0; border-radius:10px; }
body.dark .pblock { color:#e89b9b; }
body.dark .encoder-container { background:rgba(255,255,255,0.04); border:2px solid rgba(255,255,255,0.15); }
body.dark .encoder-indicator { background:linear-gradient(#67d4a4,#67d4a400); }
body.dark .encoder-btn { background:rgba(255,255,255,0.06); border-color:rgba(255,255,255,0.2); color:#aebfd0; }
body.dark .encoder-btn.pressed { background:rgba(103,212,164,0.25); color:#eafff5; border-color:rgba(103,212,164,0.6); }
body.dark .ota-btn { background:rgba(103,212,164,0.2); color:#8fe6bf; border:1px solid rgba(103,212,164,0.5); border-radius:10px; }
body.dark .ota-progress { background:rgba(255,255,255,0.08); }
body.dark .ota-progress-bar { background:linear-gradient(90deg,#4f8fd8,#67d4a4); }
body.dark .footer a { color:#8fc1ea; }
body.dark .footer button { background:rgba(224,86,86,0.15); border:1px solid rgba(224,86,86,0.4); color:#e89b9b; border-radius:10px; }
body.dark .footer button.secondary { background:rgba(255,255,255,0.06); border:1px solid rgba(255,255,255,0.15); color:#c2d0dd; }
body.dark .row label { color:#c2d0dd; }
body.dark .row input[type=text],body.dark .row input[type=password],body.dark .row input[type=number],body.dark .row select,body.dark .sched-times input,body.dark .sched-times select { background:rgba(12,18,26,0.7); border:1px solid rgba(255,255,255,0.14); color:#e6eef6; border-radius:8px; }
body.dark .row input[type=checkbox] { accent-color:#67d4a4; }
body.dark .btns button { background:rgba(103,212,164,0.22); color:#9feac6; border:1px solid rgba(103,212,164,0.5); border-radius:12px; }
body.dark .btns button.secondary { background:rgba(255,255,255,0.06); color:#c2d0dd; border:1px solid rgba(255,255,255,0.15); }
body.dark .btns button.danger { background:rgba(224,86,86,0.18); color:#e89b9b; border:1px solid rgba(224,86,86,0.45); }
body.dark #toast { background:#22384c; color:#e6eef6; border-radius:12px; }
body.dark a.back { color:#8fc1ea; }
body.dark .hist-sup { stroke:#67d4a4; }
body.dark .hist-out { stroke:#e8b173; }
body.dark .hist-grid { stroke:rgba(255,255,255,0.08); }
body.dark .hist-lbl { fill:#8fa1b3; }
body.dark .lg-sup { color:#67d4a4; }
body.dark .lg-out { color:#e8b173; }
body.dark .sched-row { background:rgba(255,255,255,0.04); border:1px solid rgba(255,255,255,0.1); border-radius:10px; }
body.dark .log-table td,body.dark .log-table th { border-color:rgba(255,255,255,0.1); color:#c2d0dd; }
body.dark .log-ERR { color:#e89b9b; font-weight:bold; }
body.dark .log-WARN { color:#e8b173; }
body.dark .det-rom { font-family:Consolas,monospace; font-size:11px; color:#8fa1b3; }
)rawliteral";

// ======================================================
//  HTML-ШАБЛОНЫ
// ======================================================

// ======================================================
//  ДАШБОРД
// ======================================================
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<title>Вентиляция — управление</title>
<style>
* { margin:0; padding:0; box-sizing:border-box; }
body { font-family:'Segoe UI',Arial,sans-serif; background:#0a0a0a; color:#00ff88; display:flex; justify-content:center; min-height:100vh; }
.container { background:#1a1a2e; padding:25px; border-radius:20px; border:2px solid #00ff88; box-shadow:0 0 60px #00ff8833; max-width:560px; width:94%; margin:15px 0; text-align:center; }
.asc { display:none; }
h1 { font-size:20px; border-bottom:2px solid #00ff8844; padding-bottom:12px; margin-bottom:12px; }
.statusbar { font-size:11px; color:#8888aa; margin-bottom:10px; }
.badge { padding:1px 6px; border-radius:6px; font-size:10px; }
.badge.ok { background:#00ff8822; color:#00ff88; }
.badge.warn { background:#ffaa0022; color:#ffaa00; }
.alarms { background:#ff444422; border:1px solid #ff4444; color:#ff8888; padding:8px; border-radius:8px; margin:8px 0; font-size:13px; text-align:left; }
.bypass-banner { background:#ff4444; color:#fff; font-weight:bold; padding:8px; border-radius:8px; margin:8px 0; font-size:13px; animation:blink 1s step-start infinite; }
@keyframes blink { 50% { opacity:0.35; } }
.row.bypass-on { background:#ff444422; border:1px solid #ff4444; border-radius:6px; padding:4px 6px; }
.row.bypass-on label { color:#ff8888; font-weight:bold; }
.sensors-display { display:grid; grid-template-columns:1fr 1fr 1fr; gap:10px; margin:10px 0; }
.sensor-item { background:#0a0a0a; padding:10px; border-radius:8px; border:1px solid #00ff8844; }
.sensor-item .name { color:#ffaa00; font-size:12px; }
.sensor-item .value { font-size:22px; font-weight:bold; }
.sensor-item .status { font-size:10px; color:#8888aa; }
.sensor-item.off { border-color:#ff444466; }
.hist-card { background:#0a0a0a; border:1px solid #00ff8844; border-radius:8px; padding:10px; margin:10px 0; text-align:left; }
.hist-title { font-size:12px; color:#ffaa00; margin-bottom:6px; }
.hist-legend { float:right; font-size:11px; }
.lg-sup { color:#00ff88; }
.lg-out { color:#ffaa00; }
#histSvg { width:100%; height:150px; display:block; }
.hist-sup { stroke:#00ff88; fill:none; stroke-width:1.5; }
.hist-out { stroke:#ffaa00; fill:none; stroke-width:1.5; }
.hist-grid { stroke:#00ff8822; stroke-width:0.5; }
.hist-lbl { fill:#8888aa; font-size:9px; }
.fan-control { background:#0a0a0a; padding:10px; border-radius:8px; margin:10px 0; border:1px solid #00ff8844; }
.fan-bar { width:100%; height:18px; background:#1a1a2e; border-radius:9px; overflow:hidden; margin:6px 0; }
.fan-bar-fill { height:100%; background:#00ff88; transition:width .3s; }
input[type=range] { width:100%; accent-color:#00ff88; }
.mode-row { display:flex; gap:6px; justify-content:center; margin:10px 0; }
.mode-btn { flex:1; background:#0a0a0a; border:1px solid #00ff8844; color:#8888aa; padding:8px 0; border-radius:8px; cursor:pointer; font-size:13px; font-weight:bold; }
.mode-btn.active { background:#00ff8822; border-color:#00ff88; color:#00ff88; }
.season-line { font-size:12px; color:#8888aa; margin:2px 0 8px; }
.season-line .badge { margin-left:8px; }
.proc-grid { display:grid; grid-template-columns:1fr 1fr; gap:8px; margin:10px 0; }
.proc-card { background:#0a0a0a; border:1px solid #00ff8844; border-radius:8px; padding:10px; font-size:12px; }
.proc-card .pname { color:#ffaa00; font-size:13px; margin-bottom:5px; }
.proc-card .plimits { color:#8888aa; font-size:11px; margin-bottom:5px; }
.proc-card .pblock { color:#ff8888; font-size:11px; min-height:14px; margin-bottom:4px; }
.proc-card button { background:#00ff8833; border:1px solid #00ff8866; color:#00ff88; padding:3px 8px; border-radius:6px; cursor:pointer; font-size:11px; margin:2px 1px; }
.relay-status { display:grid; grid-template-columns:1fr 1fr; gap:8px; margin:10px 0; }
.relay-item { background:#0a0a0a; padding:8px; border-radius:8px; border:1px solid #ff444466; font-size:12px; }
.relay-item.on { border-color:#00ff88; background:#00ff8811; }
.relay-item .rname { color:#ffaa00; font-size:11px; display:block; }
.relay-item button { margin-top:5px; background:#00ff8833; border:1px solid #00ff8866; color:#00ff88; padding:3px 12px; border-radius:6px; cursor:pointer; font-size:12px; }
.encoder-container { position:relative; width:170px; height:170px; margin:12px auto; background:#0a0a0a; border-radius:50%; border:3px solid #00ff88; }
.encoder-ticks { position:absolute; inset:7px; border-radius:50%; border:2px dashed #00ff8833; }
.encoder-indicator { position:absolute; width:5px; height:68px; background:linear-gradient(#00ff88,#00ff8800); border-radius:3px; top:15px; left:50%; transform-origin:50% 70px; transform:translateX(-50%) rotate(0deg); }
.encoder-btn { position:absolute; width:52px; height:52px; background:#00ff8833; border:2px solid #00ff88; border-radius:50%; top:50%; left:50%; transform:translate(-50%,-50%); display:flex; align-items:center; justify-content:center; font-size:11px; }
.encoder-btn.pressed { background:#ff4444; border-color:#ff4444; color:#0a0a0a; }
.info-grid { display:grid; grid-template-columns:1fr 1fr; gap:10px; margin:8px 0; }
.info-item { background:#0a0a0a; padding:6px; border-radius:8px; border:1px solid #00ff8844; }
.info-label { font-size:10px; color:#8888aa; text-transform:uppercase; }
.info-value { font-size:15px; font-weight:bold; }
.ota-section { margin:12px 0; padding:12px; border:1px solid #ffaa0044; border-radius:10px; background:#0a0a0a; }
.ota-section h3 { color:#ffaa00; font-size:13px; margin-bottom:8px; }
.ota-btn { background:#ffaa00; color:#0a0a0a; border:none; padding:8px 20px; border-radius:8px; font-size:14px; font-weight:bold; cursor:pointer; }
.ota-btn:disabled { opacity:.5; }
.ota-file-input { display:none; }
.ota-progress { width:100%; height:9px; background:#1a1a2e; border-radius:5px; overflow:hidden; margin-top:8px; display:none; }
.ota-progress-bar { height:100%; width:0%; background:#ffaa00; transition:width .4s; }
.ota-message { font-size:11px; color:#8888aa; margin-top:5px; }
.footer { margin-top:12px; font-size:12px; color:#8888aa; }
.footer a { color:#00ff88; text-decoration:none; font-weight:bold; }
.footer button { background:#ff444433; border:1px solid #ff4444; color:#ff8888; padding:4px 12px; border-radius:6px; cursor:pointer; margin-left:10px; }
.footer button.secondary { background:#00ff8833; border:1px solid #00ff88; color:#00ff88; }
</style>
<style>__TERMINAL_CSS__</style>
<style>__LIGHT_CSS__</style>
<style>__DARK_CSS__</style>
</head>
<body class='__THEME__'>
<div class='container'>
<h1><span class='em'>🌀</span><span class='asc'>[VENT]</span> УПРАВЛЕНИЕ ВЕНТИЛЯЦИЕЙ</h1>
<div class='statusbar'>
IP: <span id='ip'>__IP__</span> | <span id='time'>--</span> <span id='ntp' class='badge warn'>NTP</span> <span id='mqtt' class='badge warn'>MQTT</span><br>
<span id='wifiWrap'><span id='wifi'>...</span> | </span>FW: <span id='fw'>-</span> | Режим: <span id='mode'>-</span> | RAM: <span id='heap' title='минимум с загрузки'>-</span> | Аптайм: <span id='up'>-</span><br>
<span id='reboots'>-</span> перезагрузок | Причина: <span id='resetReason'>-</span>
</div>
<div id='bypassBanner' class='bypass-banner' style='display:none'><span class='em'>⚠️</span><span class='asc'>[!]</span> СЕРВИСНЫЙ РЕЖИМ — защиты нагрева отключены</div>
<div id='alarms' class='alarms' style='display:none'></div>
<div class='sensors-display'>
<div class='sensor-item off' id='s0'><div class='name' id='srole0'>Датчик 1</div><div class='value' id='sval0'>--.-</div><div class='status' id='sst0'>°C</div></div>
<div class='sensor-item off' id='s1'><div class='name' id='srole1'>Датчик 2</div><div class='value' id='sval1'>--.-</div><div class='status' id='sst1'>°C</div></div>
<div class='sensor-item off' id='s2'><div class='name' id='srole2'>Датчик 3</div><div class='value' id='sval2'>--.-</div><div class='status' id='sst2'>°C</div></div>
</div>
<div class='hist-card'>
<div class='hist-title'>Температуры за 24 ч<span class='hist-legend'><span class='lg-sup'>— приток</span> <span class='lg-out'>— выход</span></span></div>
<svg id='histSvg' viewBox='0 0 560 150' preserveAspectRatio='none'></svg>
</div>
<div class='fan-control'>
<div style='display:flex;justify-content:space-between'><span>Вентилятор</span><span id='fanText'>0%</span></div>
<div class='fan-bar'><div class='fan-bar-fill' id='fanBar' style='width:0%'></div></div>
<input type='range' min='0' max='100' step='5' id='fanSlider' onchange='setFan(this.value)'>
</div>
<div class='mode-row'>
<button class='mode-btn' id='m0' onclick='setMode(0)'>OFF</button>
<button class='mode-btn' id='m1' onclick='setMode(1)'>MANUAL</button>
<button class='mode-btn' id='m2' onclick='setMode(2)'>AUTO</button>
</div>
<div class='mode-row'>
<button class='mode-btn' id='sm0' onclick='setSeason(0)'>Сезон: Авто</button>
<button class='mode-btn' id='sm1' onclick='setSeason(1)'><span class='em'>❄️</span><span class='asc'>[W]</span> Зима</button>
<button class='mode-btn' id='sm2' onclick='setSeason(2)'><span class='em'>☀️</span><span class='asc'>[S]</span> Лето</button>
</div>
<div class='season-line'>Активный сезон: <span id='seasonState'>-</span> <span id='purgeBadge' class='badge ok' style='display:none'>продувка…</span></div>
<div class='proc-grid'>
<div class='proc-card'>
<div class='pname'><span class='em'>🌬️</span><span class='asc'>[DMP]</span> Клапан: <span id='dState'>-</span></div>
<div class='plimits'>Концевики: <span id='dLim'>-</span></div>
<button onclick='setDamper(true)'>Открыть</button><button onclick='setDamper(false)'>Закрыть</button>
</div>
<div class='proc-card'>
<div class='pname'><span class='em'>🔥</span><span class='asc'>[HEAT]</span> Нагрев: <span id='hStages'>0</span> ст.</div>
<div class='pblock' id='hBlock'></div>
<button onclick='setHeat(0)'>Выкл</button><button onclick='setHeat(1)'>Ст.1</button><button onclick='setHeat(2)'>Ст.2</button>
</div>
</div>
<div class='relay-status' id='relays'></div>
<div class='ota-section'>
<h3><span class='em'>📡</span><span class='asc'>[OTA]</span> ОБНОВЛЕНИЕ ПРОШИВКИ (OTA)</h3>
<button class='ota-btn' id='otaBtn' onclick="document.getElementById('otaFile').click()"><span class='em'>📤</span><span class='asc'>[UP]</span> Выбрать файл (.bin)</button>
<input type='file' class='ota-file-input' id='otaFile' accept='.bin'>
<div class='ota-progress' id='otaProg'><div class='ota-progress-bar' id='otaBar'></div></div>
<div class='ota-message' id='otaMsg'>Выберите файл прошивки</div>
</div>
<div class='footer'><button class='secondary' onclick="location.href='/settings'"><span class='em'>⚙️</span><span class='asc'>[CFG]</span> Настройки</button><button class='secondary' onclick="location.href='/log'"><span class='em'>📝</span><span class='asc'>[LOG]</span> Журнал</button><button class='danger' onclick='reboot()'>Перезагрузка</button></div>
</div>
<script>
let relayState=[false,false,false,false];
function tok(){return localStorage.getItem('ventApiToken')||'';}
function apiPost(url,body){
return fetch(url,{method:'POST',headers:{'Content-Type':'application/json','X-API-Key':tok()},body:JSON.stringify(body)}).then(r=>{
if(r.status===401){const t=prompt('Требуется токен API (X-API-Key):');if(t){localStorage.setItem('ventApiToken',t);return fetch(url,{method:'POST',headers:{'Content-Type':'application/json','X-API-Key':t},body:JSON.stringify(body)});}}
return r;});
}
function post(cmd){return apiPost('/api/cmd',cmd);}
function setFan(v){post({cmd:'fan',speed:+v});}
function toggleRelay(i){post({cmd:'relay',idx:i,on:!relayState[i]});}
function reboot(){if(confirm('Перезагрузить устройство?'))post({cmd:'reboot'});}
function setMode(m){post({cmd:'mode',mode:m});}
function setDamper(o){post({cmd:'damper',open:o});}
function setHeat(n){post({cmd:'heat',stages:n});}
function setSeason(s){post({cmd:'season',season:s});}
function buildRelays(roles){
const c=document.getElementById('relays');
if(c.dataset.roles===JSON.stringify(roles))return;
c.dataset.roles=JSON.stringify(roles);
c.innerHTML='';
for(let i=0;i<4;i++){
const d=document.createElement('div');
d.className='relay-item';d.id='r'+i;
d.innerHTML="<span class='rname'>Реле "+(i+1)+" — "+roles[i]+"</span><span id='rst"+i+"'></span><br><button onclick='toggleRelay("+i+")'>Вкл/Выкл</button>";
c.appendChild(d);
}
}
function poll(){
fetch('/api/status').then(r=>r.json()).then(d=>{
const T=document.body.classList.contains('terminal');
document.getElementById('time').textContent=d.time;
const ntp=document.getElementById('ntp');
ntp.textContent=d.ntp?(T?'NTP OK':'NTP ✓'):(T?'NTP --':'NTP ✗');ntp.className='badge '+(d.ntp?'ok':'warn');
const mq=document.getElementById('mqtt');
mq.textContent=d.mqtt?(T?'MQTT OK':'MQTT ✓'):(T?'MQTT --':'MQTT ✗');mq.className='badge '+(d.mqtt?'ok':'warn');
document.getElementById('wifi').textContent=d.wifi;
// в обычном режиме STA IP дублирует строку выше — показываем Wi-Fi только при AP/проблемах
document.getElementById('wifiWrap').style.display=(!d.ap&&/^STA \d+\.\d+\.\d+\.\d+$/.test(d.wifi||''))?'none':'';
const fwEl=document.getElementById('fw');
fwEl.textContent=d.fw;
fwEl.title='Сборка: '+(d.fwTs||'')+' | Причина сброса: '+(d.resetReason||'?')+' | Перезагрузок: '+(d.reboots||0);
const hp=document.getElementById('heap');
hp.textContent=(d.heap/1024).toFixed(0)+' КБ';
hp.title='Свободно: '+(d.heap/1024).toFixed(1)+' КБ, минимум с загрузки: '+(d.heapMin/1024).toFixed(1)+' КБ';
hp.style.color=T?'':((d.heap<40000||d.heapMin<30000)?'#ff8888':'');
const u=d.uptime||0;
document.getElementById('up').textContent=Math.floor(u/86400)+'д '+String(Math.floor(u%86400/3600)).padStart(2,'0')+':'+String(Math.floor(u%3600/60)).padStart(2,'0');
document.getElementById('reboots').textContent=d.reboots||0;
document.getElementById('resetReason').textContent=d.resetReason||'?';
document.getElementById('mode').textContent=d.mode;
const modes=['OFF','MANUAL','AUTO'];
for(let i=0;i<3;i++)document.getElementById('m'+i).className='mode-btn'+(d.mode===modes[i]?' active':'');
const seasons=['Авто','❄️ Зима','☀️ Лето'];
for(let i=0;i<3;i++)document.getElementById('sm'+i).className='mode-btn'+((d.seasonMode||0)===i?' active':'');
document.getElementById('seasonState').textContent=d.winter?(T?'WINTER':'❄️ Зима'):(T?'SUMMER':'☀️ Лето');
document.getElementById('purgeBadge').style.display=d.purge?'inline-block':'none';
document.getElementById('dState').textContent=d.damper.state;
document.getElementById('dLim').textContent='откр:'+(d.damper.open?(T?'+':'✓'):(T?'-':'—'))+' закр:'+(d.damper.closed?(T?'+':'✓'):(T?'-':'—'));
document.getElementById('hStages').textContent=d.heat.stages;
document.getElementById('hBlock').textContent=d.heat.blocked?((T?'[!] ':'⛔ ')+d.heat.blocked):'';
const al=document.getElementById('alarms');
if(d.alarms&&d.alarms.length){al.style.display='block';al.innerHTML=d.alarms.map(a=>(a.b?(T?'[!!] ':'⛔ '):(T?'[!] ':'⚠️ '))+a.t).join('<br>');}
else al.style.display='none';
document.getElementById('bypassBanner').style.display=d.serviceBypass?'block':'none';
for(let i=0;i<3;i++){
  document.getElementById('srole'+i).textContent='Датчик '+(i+1)+' — '+d.sensorRoles[i];
  const el=document.getElementById('s'+i);
  if(d.tempFound[i]){document.getElementById('sval'+i).textContent=d.temps[i].toFixed(1);document.getElementById('sst'+i).textContent=T?'°C OK':'°C ✅';el.className='sensor-item';}
  else{document.getElementById('sval'+i).textContent='--.-';document.getElementById('sst'+i).textContent=T?'[x] нет датчика':'❌ нет датчика';el.className='sensor-item off';}
}
document.getElementById('fanText').textContent=d.fan+'%';
document.getElementById('fanBar').style.width=d.fan+'%';
const sl=document.getElementById('fanSlider');
if(document.activeElement!==sl)sl.value=d.fan;
buildRelays(d.relayRoles);
relayState=d.relays;
for(let i=0;i<4;i++){
const el=document.getElementById('r'+i);
el.className='relay-item '+(d.relays[i]?'on':'off');
document.getElementById('rst'+i).textContent=d.relays[i]?'ВКЛ':'ВЫКЛ';
}
document.getElementById('encInd').style.transform='translateX(-50%) rotate('+(d.enc.pos*15)+'deg)';
document.getElementById('encBtn').className='encoder-btn '+(d.enc.sw?'pressed':'');
document.getElementById('encPos').textContent=d.enc.pos;
document.getElementById('encDelta').textContent=(d.enc.delta>0?'+':'')+d.enc.delta;
}).catch(e=>console.error(e));
}
document.getElementById('otaFile').addEventListener('change',function(e){
const f=e.target.files[0];if(!f)return;
const btn=document.getElementById('otaBtn');btn.disabled=true;
const msg=document.getElementById('otaMsg');msg.textContent='Подготовка: '+f.name;
const prog=document.getElementById('otaProg');prog.style.display='block';
const bar=document.getElementById('otaBar');bar.style.width='0%';
const fd=new FormData();fd.append('firmware',f,f.name);
const x=new XMLHttpRequest();
x.open('POST','/ota/update',true);x.timeout=120000;x.setRequestHeader('X-API-Key',tok());
if(tok())x.setRequestHeader('X-API-Key',tok());
x.upload.onprogress=function(ev){if(ev.lengthComputable){const p=Math.round(ev.loaded/ev.total*100);bar.style.width=p+'%';msg.textContent='Отправка: '+p+'%';}};
x.onload=function(){try{const d=JSON.parse(x.responseText);msg.textContent=d.message||'Готово';bar.style.width='100%';if(d.success)setTimeout(()=>location.reload(),4000);}catch(err){msg.textContent='Ошибка ответа';}btn.disabled=false;};
x.onerror=function(){msg.textContent='Ошибка сети';btn.disabled=false;prog.style.display='none';};
x.ontimeout=function(){msg.textContent='Таймаут';btn.disabled=false;prog.style.display='none';};
x.send(fd);
});
function drawHist(){
fetch('/api/history').then(r=>r.json()).then(d=>{
const pts=d.points||[];const svg=document.getElementById('histSvg');
if(!pts.length){svg.innerHTML='';return;}
let mn=1e9,mx=-1e9;
pts.forEach(p=>{[p[1],p[2]].forEach(v=>{if(v!=null){if(v<mn)mn=v;if(v>mx)mx=v;}});});
if(mn>mx){mn=0;mx=30;}
if(mx-mn<5){const c=(mx+mn)/2;mn=c-2.5;mx=c+2.5;}
const W=560,H=150,P=18;
const x=i=>P+(W-2*P)*i/(pts.length-1||1);
const y=v=>H-P-(H-2*P)*(v-mn)/(mx-mn);
let sup='',out='';
pts.forEach((p,i)=>{if(p[1]!=null)sup+=x(i).toFixed(1)+','+y(p[1]).toFixed(1)+' ';if(p[2]!=null)out+=x(i).toFixed(1)+','+y(p[2]).toFixed(1)+' ';});
let g='';
for(let k=0;k<=3;k++){const gv=mn+(mx-mn)*k/3;const gy=y(gv);g+="<line class='hist-grid' x1='"+P+"' y1='"+gy.toFixed(1)+"' x2='"+(W-P)+"' y2='"+gy.toFixed(1)+"'/><text class='hist-lbl' x='2' y='"+(gy+3).toFixed(1)+"'>"+gv.toFixed(0)+"</text>";}
svg.innerHTML=g+"<polyline class='hist-sup' points='"+sup+"'/><polyline class='hist-out' points='"+out+"'/>";
}).catch(()=>{});
}
setInterval(drawHist,60000);drawHist();
setInterval(poll,1000);poll();
</script>
</body>
</html>
)rawliteral";

// ======================================================
//  СТРАНИЦА НАСТРОЕК (отдельная)
// ======================================================
const char SETTINGS_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<title>Вентиляция — настройки</title>
<style>
* { margin:0; padding:0; box-sizing:border-box; }
body { font-family:'Segoe UI',Arial,sans-serif; background:#0a0a0a; color:#00ff88; display:flex; justify-content:center; min-height:100vh; }
.container { background:#1a1a2e; padding:25px; border-radius:20px; border:2px solid #00ff88; max-width:640px; width:94%; margin:15px 0; }
.asc { display:none; }
h1 { font-size:20px; border-bottom:2px solid #00ff8844; padding-bottom:12px; margin-bottom:15px; text-align:center; }
.group { background:#0a0a0a; border:1px solid #00ff8844; border-radius:10px; padding:14px; margin:12px 0; }
.group h2 { font-size:14px; color:#ffaa00; margin-bottom:10px; }
.row { display:flex; align-items:center; justify-content:space-between; gap:10px; margin:7px 0; font-size:13px; }
.row label { flex:1; color:#ccccdd; }
.row input[type=text],.row input[type=password],.row input[type=number],.row select { background:#1a1a2e; border:1px solid #00ff8844; color:#00ff88; padding:5px 8px; border-radius:6px; font-size:13px; width:190px; }
.row input[type=checkbox] { width:18px; height:18px; accent-color:#00ff88; }
.hint { font-size:11px; color:#8888aa; margin-top:6px; }
.bypass-banner { background:#ff4444; color:#fff; font-weight:bold; padding:8px; border-radius:8px; margin:8px 0; font-size:13px; animation:blink 1s step-start infinite; }
@keyframes blink { 50% { opacity:0.35; } }
.row.bypass-on { background:#ff444422; border:1px solid #ff4444; border-radius:6px; padding:4px 6px; }
.row.bypass-on label { color:#ff8888; font-weight:bold; }
.btns { text-align:center; margin:15px 0; }
.btns button { background:#00ff88; color:#0a0a0a; border:none; padding:10px 25px; border-radius:8px; font-size:15px; font-weight:bold; cursor:pointer; margin:4px; }
.btns button.secondary { background:#00ff8833; color:#00ff88; border:1px solid #00ff88; }
.btns button.danger { background:#ff444433; color:#ff8888; border:1px solid #ff4444; }
.testbtn { background:#00ff8833; border:1px solid #00ff88; color:#00ff88; padding:5px 12px; border-radius:6px; cursor:pointer; font-size:12px; }
.sched-row { border:1px solid #00ff8833; border-radius:6px; padding:6px; margin:6px 0; }
.sched-days label { font-size:11px; color:#ccccdd; margin-right:5px; white-space:nowrap; }
.sched-days input { width:auto !important; }
.sched-times { display:flex; gap:4px; align-items:center; margin-top:4px; flex-wrap:wrap; }
.sched-times input[type=time] { width:110px; }
.sched-times select { width:100px; }
.sched-times input[type=number] { width:70px; }
#toast { position:fixed; bottom:20px; left:50%; transform:translateX(-50%); background:#00ff88; color:#0a0a0a; padding:10px 20px; border-radius:8px; font-weight:bold; display:none; z-index:9; }
a.back { color:#00ff88; text-decoration:none; font-size:13px; }
</style>
<style>__TERMINAL_CSS__</style>
<style>__LIGHT_CSS__</style>
<style>__DARK_CSS__</style>
</head>
<body class='__THEME__'>
<div class='container'>
<a class='back' href='/'>← На главную</a>
<h1><span class='em'>⚙️</span><span class='asc'>[CFG]</span> НАСТРОЙКИ СИСТЕМЫ</h1>
<div id='bypassBanner' class='bypass-banner' style='display:none'><span class='em'>⚠️</span><span class='asc'>[!]</span> СЕРВИСНЫЙ РЕЖИМ — защиты нагрева отключены</div>

<div class='group'><h2><span class='em'>📶</span><span class='asc'>[NET]</span> Сеть</h2>
<div class='row'><label>Wi-Fi SSID</label><input type='text' id='wifi_ssid' maxlength='32'></div>
<div class='row'><label>Wi-Fi пароль</label><input type='password' id='wifi_pass' maxlength='64'></div>
<div class='row'><label>Имя устройства (hostname)</label><input type='text' id='hostname' maxlength='31'></div>
<div class='row'><label>SSID точки доступа (при сбое Wi-Fi)</label><input type='text' id='ap_ssid' maxlength='32'></div>
<div class='row'><label>Пароль точки доступа (мин. 8)</label><input type='password' id='ap_pass' maxlength='64'></div>
<div class='hint'>После изменения сети требуется перезагрузка. При неудачном подключении плата поднимает точку доступа — страница настроек доступна на 192.168.4.1.</div>
</div>

<div class='group'><h2><span class='em'>🔌</span><span class='asc'>[DEV]</span> Устройства и роли</h2>
<div class='row'><label>LCD-дисплей</label><input type='checkbox' id='lcd_enabled'></div>
<div class='row'><label>Датчики температуры</label><input type='checkbox' id='sensors_enabled'></div>
<div class='hint'>Каждому найденному датчику назначается роль — привязка по уникальному ROM сохраняет её при переподключении датчиков местами. Список обновляется при сканировании шины.</div>
<div id='detList'><div class='hint'>Датчики не найдены…</div></div>
<div class='row'><label>Калибровка датчика 1, °C</label><input type='number' step='0.1' id='sensor_offset0' min='-10' max='10'></div>
<div class='row'><label>Калибровка датчика 2, °C</label><input type='number' step='0.1' id='sensor_offset1' min='-10' max='10'></div>
<div class='row'><label>Калибровка датчика 3, °C</label><input type='number' step='0.1' id='sensor_offset2' min='-10' max='10'></div>
<div class='row'><label>Уведомлять о перегреве стабилизатора</label><input type='checkbox' id='vreg_alarm_enabled'></div>
<div class='row'><label>Порог перегрева стабилизатора, °C</label><input type='number' step='1' id='vreg_alarm_temp' min='30' max='120'></div>
<div class='row'><label>Реле 1 — роль</label><select id='relay_role0'><option value='0'>Не используется</option><option value='1'>Питание вентилятора</option><option value='2'>Клапан</option><option value='3'>Нагрев ступень 1</option><option value='4'>Нагрев ступень 2</option><option value='5'>AUX</option></select></div>
<div class='row'><label>Реле 2 — роль</label><select id='relay_role1'><option value='0'>Не используется</option><option value='1'>Питание вентилятора</option><option value='2'>Клапан</option><option value='3'>Нагрев ступень 1</option><option value='4'>Нагрев ступень 2</option><option value='5'>AUX</option></select></div>
<div class='row'><label>Реле 3 — роль</label><select id='relay_role2'><option value='0'>Не используется</option><option value='1'>Питание вентилятора</option><option value='2'>Клапан</option><option value='3'>Нагрев ступень 1</option><option value='4'>Нагрев ступень 2</option><option value='5'>AUX</option></select></div>
<div class='row'><label>Реле 4 — роль</label><select id='relay_role3'><option value='0'>Не используется</option><option value='1'>Питание вентилятора</option><option value='2'>Клапан</option><option value='3'>Нагрев ступень 1</option><option value='4'>Нагрев ступень 2</option><option value='5'>AUX</option></select></div>
<div class='row'><label>Концевики клапана</label><select id='limits_mode'><option value='0'>Отключены</option><option value='1'>Только отображение</option><option value='2'>Участвуют в автоматике</option></select></div>
<div class='hint'>Отключение устройств безопасно: система продолжит работу без них. Роли применяются сразу.</div>
</div>

<div class='group'><h2><span class='em'>🕐</span><span class='asc'>[TIME]</span> Время (NTP)</h2>
<div class='row'><label>NTP-сервер</label><input type='text' id='ntp_server' maxlength='63'></div>
<div class='row'><label>Интервал синхронизации, мин</label><input type='number' id='ntp_interval_min' min='1' max='1440'></div>
<div class='row'><label>Часовой пояс (POSIX)</label><input type='text' id='timezone' maxlength='31'></div>
<div class='hint'>Для Москвы: MSK-3 (UTC+3).</div>
</div>

<div class='group'><h2><span class='em'>📝</span><span class='asc'>[LOG]</span> Логирование</h2>
<div class='row'><label>Syslog на log-сервер</label><input type='checkbox' id='syslog_enabled'></div>
<div class='row'><label>IP log-сервера</label><input type='text' id='syslog_ip' maxlength='15'></div>
<div class='row'><label>Порт</label><input type='number' id='syslog_port' min='1' max='65535'></div>
<div class='row'><label>Уровень</label><select id='log_level'><option value='0'>Основной</option><option value='1'>Подробный</option></select></div>
<div class='row'><label>Отладочный вывод в Serial</label><input type='checkbox' id='serial_debug'></div>
<div class='hint'>Основной: события, аварии, изменения. Подробный: плюс периодический статус каждые 10 с.</div>
</div>

<div class='group'><h2><span class='em'>🌬️</span><span class='asc'>[DMP]</span> Клапан</h2>
<div class='row'><label>Таймаут хода, с</label><input type='number' id='damper_timeout_s' min='5' max='300'></div>
<div class='hint'>Концевики: GPIO4 (открыт), GPIO5 (закрыт) — сухие контакты на GND. Режим использования концевиков — в группе «Устройства и роли». Привод пружинный: реле включено = клапан открывается.</div>
</div>

<div class='group'><h2><span class='em'>🌗</span><span class='asc'>[SEAS]</span> Сезон (Зима/Лето)</h2>
<div class='row'><label>Сезонный режим</label><select id='season_mode'><option value='0'>Авто (по притоку)</option><option value='1'>Зима</option><option value='2'>Лето</option></select></div>
<div class='row'><label>Входить в зиму при притоке ≤, °C</label><input type='number' step='0.5' id='winter_on_temp' min='-30' max='30'></div>
<div class='row'><label>Переходить в лето при притоке ≥, °C</label><input type='number' step='0.5' id='winter_off_temp' min='-30' max='30'></div>
<div class='row'><label>Стабилизация притока перед оценкой, с</label><input type='number' id='season_stab_s' min='30' max='900'></div>
<div class='row'><label>Текущий сезон</label><span id='seasonNow'>-</span></div>
<div class='hint'>Летом нагрев полностью запрещён (кроме сервисного обхода). Автопереключение оценивается только при работающем вентиляторе и не раньше, чем приток «продержится» на месте время стабилизации: сразу после пуска и после стоянки датчик у клапана показывает тепло помещения, а не улицу.</div>
</div>

<div class='group'><h2><span class='em'>🤖</span><span class='asc'>[AUTO]</span> Автоматика (режим AUTO)</h2>
<div class='row'><label>Скорость вентилятора, %</label><input type='number' id='auto_fan_speed' min='0' max='100'></div>
<div class='row'><label>Уставка температуры притока, °C</label><input type='number' step='0.5' id='supply_setpoint'></div>
<div class='row'><label>Порог начала нагрева (приток ниже), °C</label><input type='number' step='0.5' id='heat_min_temp'></div>
<div class='row'><label>Гистерезис ступеней, °C</label><input type='number' step='0.5' id='hysteresis'></div>
<div class='row'><label>Порог 2-й ступени ниже 1-й, °C</label><input type='number' step='0.5' id='stage2_delta'></div>
<div class='row'><label>Погодозависимая уставка</label><input type='checkbox' id='weather_enabled'></div>
<div class='row'><label>Коэффициент кривой (0–3)</label><input type='number' step='0.1' id='weather_k' min='0' max='3'></div>
<div class='row'><label>Термостат выхода (анти-перегрев)</label><input type='checkbox' id='outlet_control_enabled'></div>
<div class='row'><label>Возобновить нагрев при выходе ниже, °C</label><input type='number' step='0.5' id='outlet_min_temp' min='-30' max='90'></div>
<div class='row'><label>Отключить нагрев при выходе выше, °C</label><input type='number' step='0.5' id='outlet_max_temp' min='-30' max='90'></div>
<div class='hint'>Как считает AUTO: вентилятор на заданной скорости, клапан открыт. Нагрев стартует, когда приток опускается ниже порога начала, и ступенями держит уставку: ступень 1 — при (уставка − гистерезис), ступень 2 — ещё на «порог 2-й ступени» ниже. Погодная кривая: цель = уставка + k·(уставка − приток), в пределах [−10; +15]°C от уставки. Термостат выхода: если на выходе стало жарко (≥ верхнего порога) — нагрев паузится до остывания до нижнего; лечит перегрев даже на 1-й ступени.</div>
</div>

<div class='group'><h2><span class='em'>💨</span><span class='asc'>[PRG]</span> Продувка после нагрева</h2>
<div class='row' id='rowRunon'><label id='lblRunon'>Длительность продувки, с</label><input type='number' id='fan_runon_s' min='0' max='600'></div>
<div class='row'><label>Скорость вентилятора при продувке, %</label><input type='number' id='purge_fan_speed' min='10' max='100'></div>
<div class='row'><label>Умная продувка (по остыванию выхода)</label><input type='checkbox' id='smart_purge_enabled' onchange='togglePurgeMode()'></div>
<div class='row' id='rowDelta' style='display:none'><label>Остудить выход на, °C</label><input type='number' step='0.5' id='purge_delta_temp' min='1' max='30'></div>
<div class='hint' id='purgeHint' style='display:none'>Умная продувка: завершение, когда выход остыл на указанную дельту (первая оценка не раньше 60 с — нагреватель остывает инерционно). Не остыл за «макс. время» → считается, что реле залипло: авария и постоянный обдув. Если нагреватель физически не грел (выход ≈ приток) — обычная продувка по времени.</div>
<div class='hint'>После выключения нагрева вентилятор обязательно продолжает продуть ТЭН на скорости продувки с открытым клапаном; только потом система останавливается и закрывает клапан.</div>
</div>

<div class='group'><h2><span class='em'>🛡️</span><span class='asc'>[SEC]</span> Защиты и сервис</h2>
<div class='row'><label>Предел перегрева выхода, °C</label><input type='number' step='0.5' id='overheat_limit'></div>
<div class='row'><label>Защита от замерзания (выход ниже порога)</label><input type='checkbox' id='freeze_enabled'></div>
<div class='row'><label>Порог замерзания выхода, °C</label><input type='number' step='0.5' id='freeze_limit' min='-30' max='30'></div>
<div class='row'><label>Детекция залипшего реле нагрева</label><input type='checkbox' id='stuck_detect_enabled'></div>
<div class='row'><label>Восстанавливать состояние после перезагрузки</label><input type='checkbox' id='restore_state'></div>
<div class='hint'>Перегрев: выход выше предела → нагрев отключён, защёлка до остывания на 2°. Замерзание: выход ниже порога → нагрев отключён, вентилятор продолжает обдув. Залипание: выход горячеет при выключенном нагреве (или не остывает за продувку) → обдув 100% до остывания. Все защёлки видны как аварии на дашборде и в HA.</div>
<div class='row' id='bypassRow'><label>Сервисный обход блокировок</label><input type='checkbox' id='service_bypass' onchange='bypassMark()'></div>
<div class='hint' style='color:#ff8888'><span class='em'>⚠️</span><span class='asc'>[!]</span> Временно отключает ВСЕ блокировки нагрева (обдув, датчики, перегрев, сезон) — для пусконаладки. Всегда выключайте после работ!</div>
</div>

<div class='group'><h2><span class='em'>🗓️</span><span class='asc'>[SCHED]</span> Расписание</h2>
<div class='row'><label>Расписание включено</label><input type='checkbox' id='sched_enabled'></div>
<div id='schedRows'></div>
<div class='hint'>Режим и уставка применяются при смене активного окна; между сменами ручное управление работает. Окно через полночь задаётся двумя записями. Время берётся из NTP. Погодозависимая уставка: sp + k·(sp − tприток), ограничена [sp−10; sp+15].</div>
</div>

<div class='group'><h2><span class='em'>⏱️</span><span class='asc'>[RES]</span> Ресурс и фильтр</h2>
<div class='row'><label>Наработка вентилятора, ч</label><span id='fanHours'>-</span></div>
<div class='row'><label>Наработка нагрева, ч</label><span id='heatHours'>-</span></div>
<div class='row'><label>Порог замены фильтра, ч (0 = выкл)</label><input type='number' id='filter_hours_limit' min='0' max='20000'></div>
<div class='row'><label>Сброс наработки</label><button class='testbtn' onclick='statsReset()'>Сбросить</button></div>
<div class='hint'>Моточасы сохраняются в NVS раз в 10 минут. При достижении порога — напоминание в Gotify и предупреждение в списке аварий (не блокирует работу).</div>
</div>

<div class='group'><h2><span class='em'>🏠</span><span class='asc'>[HA]</span> MQTT / Home Assistant</h2>
<div class='row'><label>MQTT включён</label><input type='checkbox' id='mqtt_enabled'></div>
<div class='row'><label>Брокер (IP/хост)</label><input type='text' id='mqtt_server' maxlength='63'></div>
<div class='row'><label>Порт</label><input type='number' id='mqtt_port' min='1' max='65535'></div>
<div class='row'><label>Пользователь</label><input type='text' id='mqtt_user' maxlength='31'></div>
<div class='row'><label>Пароль</label><input type='password' id='mqtt_pass' maxlength='63'></div>
<div class='row'><label>Базовый топик</label><input type='text' id='mqtt_topic' maxlength='31'></div>
<div class='row'><label>Префикс Discovery</label><input type='text' id='mqtt_discovery' maxlength='31'></div>
<div class='row'><label>Интервал публикации, с (мин. 60)</label><input type='number' id='mqtt_interval_s' min='60' max='3600'></div>
<div class='hint'>Устройство и сущности создаются в Home Assistant автоматически через MQTT Discovery. Управление: режим, вентилятор, клапан, нагрев, перезагрузка. Изменения применяются без перезагрузки. Состояние публикуется не чаще раза в минуту, но при любом изменении или команде — сразу; данные в HA считаются устаревшими только после 3 пропущенных публикаций.</div>
</div>

<div class='group'><h2><span class='em'>🔔</span><span class='asc'>[PUSH]</span> Gotify-уведомления</h2>
<div class='row'><label>Уведомления включены</label><input type='checkbox' id='gotify_enabled'></div>
<div class='row'><label>Сервер Gotify (IP/хост, без http://)</label><input type='text' id='gotify_server' maxlength='63'></div>
<div class='row'><label>Порт</label><input type='number' id='gotify_port' min='1' max='65535'></div>
<div class='row'><label>Токен приложения</label><input type='password' id='gotify_token' maxlength='63'></div>
<div class='row'><label>Проверка доставки</label><button class='testbtn' onclick='gotifyTest()'>Тестовое сообщение</button></div>
<div class='row'><label>Аварии (перегрев, клапан, датчики)</label><input type='checkbox' id='notify_alarms'></div>
<div class='row'><label>Смена режима</label><input type='checkbox' id='notify_mode'></div>
<div class='row'><label>Нагрев (ступени вкл/выкл)</label><input type='checkbox' id='notify_heat'></div>
<div class='row'><label>Клапан (открыт/закрыт)</label><input type='checkbox' id='notify_damper'></div>
<div class='row'><label>Загрузка устройства</label><input type='checkbox' id='notify_boot'></div>
<div class='row'><label>Сеть (Wi-Fi/MQTT)</label><input type='checkbox' id='notify_net'></div>
<div class='row'><label>Продувка вентилятора (старт/финиш)</label><input type='checkbox' id='notify_purge'></div>
<div class='row'><label>Доступна новая прошивка</label><input type='checkbox' id='notify_update'></div>
<div class='hint'>По умолчанию выключено. Токен создаётся в Gotify: Apps → Create Application. Очередь до 8 сообщений; при недоступности сервера сообщения теряются с записью в лог. Кнопка «Тестовое сообщение» отправляет пробное уведомление с сохранёнными настройками (работает даже при выключенных уведомлениях; сначала сохраните изменения).</div>
</div>

<div class='group'><h2><span class='em'>🎨</span><span class='asc'>[UI]</span> Интерфейс</h2>
<div class='row'><label>Оформление веб-интерфейса</label><select id='ui_theme' onchange='previewTheme(this.value)'><option value='0'>Неон (текущий)</option><option value='1'>Терминал (ч/б)</option><option value='2'>Светлая</option><option value='3'>Тёмная (стекло)</option></select></div>
<div class='row'><label>LCD: часы в дежурном режиме</label><input type='checkbox' id='lcd_clock_enabled'></div>
<div class='row'><label>Период показа часов на LCD, с</label><input type='number' id='lcd_clock_period_s' min='5' max='600'></div>
<div class='row'><label>Таймаут подсветки LCD, с (0 = всегда вкл)</label><input type='number' id='lcd_backlight_timeout_s' min='0' max='3600'></div>
<div class='row'><label>Перезагрузок с учёта: <span id='rebootCount'>-</span></label><button class='testbtn' onclick='resetRebootCount()'>Сбросить счётчик</button></div>
<div class='row'><label>Веб-интерфейс и API</label><input type='checkbox' id='web_enabled'></div>
<div class='hint'>Выключение отключает веб-интерфейс и API по сети. Включить обратно: меню LCD «Web» или MQTT-команда ventilation/cmd/web ON. OTA-обновление по сети (espota) продолжает работать.</div>
<div class='hint'>Выбор темы применяется к обеим страницам после сохранения. Часы и дата показываются на главном экране LCD ~3 с с заданным периодом; блокирующие аварии важнее часов.</div>
</div>

<div class='group'><h2><span class='em'>🔄</span><span class='asc'>[UPD]</span> Обновления</h2>
<div class='row'><label>Проверять обновления автоматически</label><input type='checkbox' id='update_check_enabled'></div>
<div class='row'><label>URL версии на сервере</label><input type='text' id='update_url' maxlength='127' placeholder='http://сервер/ventilation/version.json'></div>
<div class='row'><label>Интервал проверки, мин</label><input type='number' id='update_interval_min' min='5' max='1440'></div>
<div class='row'><label>Проверка сейчас</label><button class='testbtn' onclick='updateCheck()'>Проверить</button></div>
<div class='row'><label>Состояние</label><span id='updState'>не проверялось</span></div>
<div class='row'><label>Прошить серверную версию</label><button class='testbtn' id='updFlashBtn' onclick='updateFlash()' style='display:none'>Скачать и прошить</button></div>
<div class='hint'>Формат ответа сервера: JSON {"build":&lt;число&gt;, "version":"...", "url":".../firmware.bin", "notes":"..."} — поле build сравнивается с номером текущей сборки. Установка — только вручную (проверка и кнопка «Скачать и прошить»); после загрузки плата перезагрузится. Уведомление о новой версии — Gotify (тип «Обновление»), авария в списке и на экране.</div>
</div>

<div class='group'><h2><span class='em'>🔒</span><span class='asc'>[SEC]</span> Безопасность API</h2>
<div class='row'><label>API управления и редактирования</label><input type='checkbox' id='api_control_enabled'></div>
<div class='row'><label>Токен X-API-Key (пусто = без токена)</label><input type='password' id='api_token' maxlength='32'></div>
<div class='row'><label>Токен на устройстве</label><span id='apiTokenState'>-</span></div>
<div class='row'><label>Убрать токен с устройства</label><button class='testbtn' onclick='clearToken()'>Убрать</button></div>
<div class='hint'>Чтение (статус, история, журнал) открыто всегда. Команды, сохранение настроек и OTA через браузер требуют токен, если он задан. Браузер хранит токен локально и подставляет в заголовок X-API-Key; при ответе 401 спросит токен. При выключенном API управления команды запрещены даже с токеном; включение обратно: меню LCD «API» или MQTT ventilation/cmd/api_control ON.</div>
</div>

<div class='btns'>
<button onclick='save()'><span class='em'>💾</span><span class='asc'>[SAVE]</span> Сохранить</button>
<button class='secondary' onclick='reboot()'>Перезагрузка</button>
<button class='danger' onclick='factoryReset()'>Сброс к заводским</button>
</div>
<div class='btns'>
<button class='secondary' onclick='exportCfg()'>Скачать конфиг</button>
<button class='secondary' onclick='document.getElementById("cfgFile").click()'>Загрузить конфиг</button>
<input type='file' id='cfgFile' accept='.json,application/json' style='display:none'>
</div>
</div>
<div id='toast'></div>
<script>
const STR=['wifi_ssid','wifi_pass','hostname','ap_ssid','ap_pass','ntp_server','timezone','syslog_ip','mqtt_server','mqtt_user','mqtt_pass','mqtt_topic','mqtt_discovery','gotify_server','gotify_token','update_url'];
const NUM=['ntp_interval_min','syslog_port','damper_timeout_s','auto_fan_speed','fan_runon_s','heat_min_temp','supply_setpoint','hysteresis','stage2_delta','overheat_limit','mqtt_port','mqtt_interval_s','gotify_port','lcd_clock_period_s','sensor_offset0','sensor_offset1','sensor_offset2','lcd_backlight_timeout_s','freeze_limit','filter_hours_limit','weather_k','winter_on_temp','winter_off_temp','purge_fan_speed','outlet_min_temp','outlet_max_temp','purge_delta_temp','vreg_alarm_temp','season_stab_s','update_interval_min'];
const BOOL=['lcd_enabled','sensors_enabled','syslog_enabled','serial_debug','service_bypass','mqtt_enabled','gotify_enabled','notify_alarms','notify_mode','notify_heat','notify_damper','notify_boot','notify_net','lcd_clock_enabled','restore_state','stuck_detect_enabled','freeze_enabled','weather_enabled','sched_enabled','web_enabled','api_control_enabled','outlet_control_enabled','smart_purge_enabled','vreg_alarm_enabled','notify_purge','update_check_enabled','notify_update'];
function tok(){return localStorage.getItem('ventApiToken')||'';}
function apiPost(url,body){
return fetch(url,{method:'POST',headers:{'Content-Type':'application/json','X-API-Key':tok()},body:JSON.stringify(body)}).then(r=>{
if(r.status===401){const t=prompt('Требуется токен API (X-API-Key):');if(t){localStorage.setItem('ventApiToken',t);return fetch(url,{method:'POST',headers:{'Content-Type':'application/json','X-API-Key':t},body:JSON.stringify(body)});}}
return r;});
}
function clearToken(){if(confirm('Убрать токен с устройства? API станет открытым для команд.'))apiPost('/api/settings',{api_token:''}).then(()=>{localStorage.removeItem('ventApiToken');document.getElementById('api_token').value='';toast('Токен убран');load();});}
const DAYS=['Пн','Вт','Ср','Чт','Пт','Сб','Вс'];
function min2t(m){return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');}
function t2min(t){const p=(t||'00:00').split(':');return (+p[0])*60+(+p[1]||0);}
function buildSched(rows){
const c=document.getElementById('schedRows');c.innerHTML='';
for(let i=0;i<8;i++){
const e=rows&&rows[i]?rows[i]:{days:0,start:0,end:0,mode:1,sp:15};
const d=document.createElement('div');d.className='sched-row';d.id='sch'+i;
let dh='';for(let j=0;j<7;j++)dh+="<label><input type='checkbox' data-d='"+j+"'"+(((e.days>>j)&1)?" checked":"")+">"+DAYS[j]+"</label>";
d.innerHTML="<div class='sched-days'>"+dh+"</div><div class='sched-times'><input type='time' class='s-start' value='"+min2t(e.start)+"'> — <input type='time' class='s-end' value='"+min2t(e.end)+"'><select class='s-mode'><option value='0'>OFF</option><option value='1'>MANUAL</option><option value='2'>AUTO</option></select><input type='number' class='s-sp' step='0.5' value='"+e.sp+"' title='Уставка для AUTO'></div>";
c.appendChild(d);
d.querySelector('.s-mode').value=e.mode;
}
}
function collectSched(){
const rows=[];
for(let i=0;i<8;i++){
const d=document.getElementById('sch'+i);let days=0;
d.querySelectorAll('.sched-days input').forEach(cb=>{if(cb.checked)days|=1<<(+cb.dataset.d);});
rows.push({days:days,start:t2min(d.querySelector('.s-start').value),end:t2min(d.querySelector('.s-end').value),mode:+d.querySelector('.s-mode').value,sp:+d.querySelector('.s-sp').value});
}
return rows;
}
const SEL=['relay_role0','relay_role1','relay_role2','relay_role3','limits_mode','log_level','ui_theme','season_mode'];
const ROLE_OPTS=['Не используется','Приток / наружный','Выход','Стабилизатор (инфо)'];
let lastDet=[],lastTemps=[],lastFound=[],lastBinds=[];
function buildDetList(det,temps,foundArr){lastDet=det||[];lastTemps=temps||[];lastFound=foundArr||[];renderBinds();}
function renderBinds(){
const c=document.getElementById('detList');c.innerHTML='';
const rows=[];
lastDet.forEach(s=>rows.push({rom:s.rom,role:s.role,i:s.i,online:true}));
// сохранённые привязки датчиков, сейчас не на шине — показываем, чтобы не потерять при сохранении
(lastBinds||[]).forEach(b=>{if(!lastDet.some(s=>s.rom===b.rom))rows.push({rom:b.rom,role:b.role,online:false});});
if(!rows.length){c.innerHTML="<div class='hint'>Датчики не найдены и привязок нет. Проверьте проводку/подтяжку — шина пересканируется автоматически.</div>";return;}
rows.forEach(s=>{
const r=document.createElement('div');r.className='row';
const lbl=document.createElement('label');
let txt="<span class='det-rom'>"+s.rom+"</span>";
if(s.online&&s.i!=null&&lastFound[s.i])txt+=' · '+Number(lastTemps[s.i]).toFixed(1)+' °C';
if(!s.online)txt+=" <b>(нет на шине)</b>";
lbl.innerHTML=txt;
const sel=document.createElement('select');sel.className='det-role';sel.dataset.rom=s.rom;
ROLE_OPTS.forEach((n,i)=>{const o=document.createElement('option');o.value=i;o.text=n;if(i===s.role)o.selected=true;sel.appendChild(o);});
r.appendChild(lbl);r.appendChild(sel);c.appendChild(r);
});
}
function collectBinds(){
const binds=[];
document.querySelectorAll('#detList .det-role').forEach(sel=>{
const role=+sel.value;
if(role>0||true)binds.push({rom:sel.dataset.rom,role:role});
});
return binds;
}
function previewTheme(v){
document.body.classList.remove('terminal','light','dark');
if(v=='1') document.body.classList.add('terminal');
else if(v=='2') document.body.classList.add('light');
else if(v=='3') document.body.classList.add('dark');
}
function bypassMark(){const on=document.getElementById('service_bypass').checked;document.getElementById('bypassRow').className='row'+(on?' bypass-on':'');document.getElementById('bypassBanner').style.display=on?'block':'none';}
function togglePurgeMode(){const s=document.getElementById('smart_purge_enabled').checked;document.getElementById('rowDelta').style.display=s?'flex':'none';document.getElementById('purgeHint').style.display=s?'block':'none';document.getElementById('lblRunon').textContent=s?'Максимальное время продувки, с':'Длительность продувки, с';}
function gotifyTest(){toast('Отправка теста...');post({cmd:'gotify_test'}).then(r=>r.json()).then(res=>{if(res.success)toast('Gotify: доставлено (HTTP 200)');else toast('Gotify: '+(res.error||'ошибка'),true);}).catch(()=>toast('Ошибка сети',true));}
function renderUpd(avail,ver,build){const el=document.getElementById('updState');if(!el)return;el.textContent=avail?('доступна '+ver+' (build '+build+')'):(ver?('актуальная: '+ver):'нет данных — выполните проверку');const b=document.getElementById('updFlashBtn');if(b)b.style.display=avail?'inline-block':'none';}
function updateCheck(){toast('Проверка сервера...');post({cmd:'update_check'}).then(r=>r.json()).then(res=>{renderUpd(res.available,res.server,res.build);toast(res.available?('Новая версия: '+res.server):'Обновлений нет');}).catch(()=>toast('Ошибка сети/сервера',true));}
function updateFlash(){if(!confirm('Скачать прошивку с сервера и прошить? Плата перезагрузится после загрузки.'))return;post({cmd:'update_flash'}).then(r=>r.json()).then(res=>{toast(res.success?'Загрузка прошивки с сервера началась...':('Ошибка: '+(res.error||'нет новой версии')),res.success?false:true);}).catch(()=>toast('Ошибка сети',true));}
function resetRebootCount(){post({cmd:'reset_reboots'}).then(()=>toast('Счётчик перезагрузок сброшен'));}
function toast(t,err){const e=document.getElementById('toast');const T=document.body.classList.contains('terminal');e.textContent=t;e.style.background=T?(err?'#000':'#fff'):(err?'#ff4444':'#00ff88');e.style.color=T?(err?'#fff':'#000'):(err?'#fff':'#0a0a0a');e.style.border=T&&err?'1px solid #fff':'none';e.style.display='block';setTimeout(()=>e.style.display='none',3500);}
function load(){
fetch('/api/status').then(r=>r.json()).then(d=>{
buildDetList(d.det,d.temps,d.tempFound);
document.getElementById('seasonNow').textContent=d.winter?('Зима'+(d.seasonMode===0?' (авто)':'')):('Лето'+(d.seasonMode===0?' (авто)':''));
document.getElementById('rebootCount').textContent=d.reboots||0;
renderUpd(d.updateAvail,d.updateServer,d.updateServerBuild);
}).catch(()=>{});
fetch('/api/settings').then(r=>r.json()).then(d=>{
STR.forEach(k=>{if(d[k]!==undefined)document.getElementById(k).value=d[k];});
NUM.forEach(k=>{if(d[k]!==undefined)document.getElementById(k).value=d[k];});
BOOL.forEach(k=>{if(d[k]!==undefined)document.getElementById(k).checked=!!d[k];});
 SEL.forEach(k=>{if(d[k]!==undefined)document.getElementById(k).value=d[k];});
 previewTheme(document.getElementById('ui_theme').value);
 buildSched(d.sched);
 lastBinds=d.binds||[];renderBinds();
 bypassMark();togglePurgeMode();
document.getElementById('api_token').value=tok();
document.getElementById('apiTokenState').textContent=d.api_token_set?'установлен':'нет';
}).catch(()=>toast('Ошибка загрузки настроек',true));
}
function save(){
if(!document.getElementById('web_enabled').checked&&!confirm('Выключить веб-интерфейс и API? Страницы перестанут отвечать. Включение обратно: меню LCD «Web» или MQTT cmd/web ON.'))return;
const d={};
STR.forEach(k=>d[k]=document.getElementById(k).value);
NUM.forEach(k=>d[k]=+document.getElementById(k).value);
BOOL.forEach(k=>d[k]=document.getElementById(k).checked);
SEL.forEach(k=>{const el=document.getElementById(k);if(el)d[k]=+el.value;});
d.sched=collectSched();
d.binds=collectBinds();
const tv=document.getElementById('api_token').value;
if(tv)d.api_token=tv;
apiPost('/api/settings',d)
.then(r=>r.json()).then(res=>{
if(res.success)toast(res.reboot_needed?'Сохранено. Нужна перезагрузка (сеть)':'Сохранено');
else toast('Ошибка сохранения',true);
}).catch(()=>toast('Ошибка сети',true));
}
function post(cmd){return apiPost('/api/cmd',cmd);}
function reboot(){if(confirm('Перезагрузить устройство?'))post({cmd:'reboot'});}
function factoryReset(){if(confirm('Сбросить ВСЕ настройки к заводским? Устройство перезагрузится.'))post({cmd:'factory_reset'});}
function loadHours(){fetch('/api/status').then(r=>r.json()).then(d=>{document.getElementById('fanHours').textContent=(d.fanHours||0).toFixed(1);document.getElementById('heatHours').textContent=(d.heatHours||0).toFixed(1);}).catch(()=>{});}
function statsReset(){if(confirm('Сбросить наработку вентилятора/нагрева и напоминание о фильтре?'))post({cmd:'stats_reset'}).then(()=>{toast('Наработка сброшена');loadHours();});}
setInterval(loadHours,30000);loadHours();
function exportCfg(){fetch('/api/settings').then(r=>r.json()).then(d=>{const b=new Blob([JSON.stringify(d,null,2)],{type:'application/json'});const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download='ventilation-config.json';a.click();URL.revokeObjectURL(a.href);toast('Конфиг скачан');}).catch(()=>toast('Ошибка сети',true));}
document.getElementById('cfgFile').addEventListener('change',function(e){
const f=e.target.files[0];if(!f)return;
const rd=new FileReader();
rd.onload=function(){try{const d=JSON.parse(rd.result);apiPost('/api/settings',d).then(r=>r.json()).then(res=>{if(res.success){toast(res.reboot_needed?'Конфиг загружен. Нужна перезагрузка (сеть)':'Конфиг загружен');load();}else toast('Ошибка загрузки конфига',true);}).catch(()=>toast('Ошибка сети',true));}catch(err){toast('Неверный JSON-файл',true);}};
rd.readAsText(f);e.target.value='';
});
load();
</script>
</body>
</html>
)rawliteral";

// ======================================================
//  ЖУРНАЛ СОБЫТИЙ (отдельная страница)
// ======================================================
const char LOG_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<title>Вентиляция — журнал</title>
<style>
* { margin:0; padding:0; box-sizing:border-box; }
body { font-family:'Segoe UI',Arial,sans-serif; background:#0a0a0a; color:#00ff88; display:flex; justify-content:center; min-height:100vh; }
.container { background:#1a1a2e; padding:25px; border-radius:20px; border:2px solid #00ff88; max-width:760px; width:94%; margin:15px 0; }
.asc { display:none; }
h1 { font-size:20px; border-bottom:2px solid #00ff8844; padding-bottom:12px; margin-bottom:15px; text-align:center; }
.hint { font-size:11px; color:#8888aa; margin-top:6px; }
a.back { color:#00ff88; text-decoration:none; font-size:13px; }
.log-table { width:100%; border-collapse:collapse; font-size:12px; margin-top:10px; }
.log-table td,.log-table th { border:1px solid #00ff8833; padding:4px 6px; text-align:left; color:#ccccdd; }
.log-table th { color:#ffaa00; }
.log-ERR { color:#ff8888; font-weight:bold; }
.log-WARN { color:#ffaa00; }
</style>
<style>__TERMINAL_CSS__</style>
<style>__LIGHT_CSS__</style>
<style>__DARK_CSS__</style>
</head>
<body class='__THEME__'>
<div class='container'>
<a class='back' href='/'>← На главную</a>
<h1><span class='em'>📝</span><span class='asc'>[LOG]</span> ЖУРНАЛ СОБЫТИЙ</h1>
<div class='hint'>Последние 60 событий (RAM, очищается при перезагрузке). Обновление каждые 5 с.</div>
<table class='log-table'><thead><tr><th>Время</th><th>Уровень</th><th>Событие</th></tr></thead><tbody id='logBody'></tbody></table>
</div>
<script>
const SEV=['ERR','WARN','INFO','DBG'];
function fmtTs(ts){if(!ts)return '—';const d=new Date(ts*1000);return d.toLocaleString('ru-RU');}
function loadLog(){fetch('/api/log').then(r=>r.json()).then(d=>{const b=document.getElementById('logBody');b.innerHTML=(d.events||[]).map(e=>"<tr><td>"+fmtTs(e.ts)+"</td><td class='log-"+SEV[e.sev]+"'>"+SEV[e.sev]+"</td><td>"+e.t.replace(/</g,'&lt;')+"</td></tr>").join('');}).catch(()=>{});}
setInterval(loadLog,5000);loadLog();
</script>
</body>
</html>
)rawliteral";