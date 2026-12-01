/* Clean, lightweight network dashboard. Dynamic status/auth chunks remain in http_server.c. */
#include "router_config.h"
#define INDEX_TITLE "Network Router"
#define INDEX_CHUNK_HEAD "<!doctype html>\\
<html lang='en'>\\
<head>\\
<meta charset='UTF-8'>\\
<meta name='viewport' content='width=device-width, initial-scale=1, viewport-fit=cover'>\\
<title>" INDEX_TITLE "</title>\\
<link rel='icon' href='/favicon.png'>\\
<style>\\
:root{color-scheme:light;--bg:#f2f3f7;--card:#fff;--text:#15171b;--muted:#737782;--line:#e5e7ec;--blue:#1677ff;--green:#20a66a}\\
*{box-sizing:border-box;margin:0;padding:0}\\
body{font-family:-apple-system,BlinkMacSystemFont,'SF Pro Display','Segoe UI',sans-serif;background:var(--bg);color:var(--text);min-height:100vh;padding:calc(16px + env(safe-area-inset-top)) 14px 24px;line-height:1.45;letter-spacing:-.01em}\\
#container{max-width:760px;margin:0 auto;padding:18px 16px;background:transparent;border:0;border-radius:0;box-shadow:none}\\
h1{font-size:1.7rem;font-weight:700;letter-spacing:-.045em;color:var(--text);margin:0}h2{font-size:1rem;font-weight:650;color:var(--text);margin:22px 0 10px}\\
header{margin-bottom:22px!important}header img{border-radius:14px!important}header div div{color:var(--muted)!important;font-size:.88rem!important}\\
.status-table{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:8px;margin:12px 0;box-shadow:0 2px 12px rgba(20,30,50,.035)}\\
.status-table table{width:100%;border-collapse:collapse}.status-table td{padding:12px 10px;font-size:.94rem;border-bottom:1px solid var(--line);overflow-wrap:anywhere}.status-table tr:last-child td{border-bottom:0}.status-table td:first-child{color:var(--muted);width:43%;text-align:left;padding-right:10px;font-size:.88rem}.status-table td:last-child{color:var(--text);font-weight:600}\\
.button-container{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:16px 0 4px}.nav-button{background:var(--card);border:1px solid var(--line);border-radius:15px;color:var(--text);text-decoration:none;text-align:center;padding:14px 10px;font-size:.92rem;font-weight:650;display:flex;align-items:center;justify-content:center;min-height:52px;transition:transform .15s,background .15s}\\
.nav-button:hover{background:#f8faff}.nav-button:active{transform:scale(.98)}a{color:var(--blue)}button,input[type=submit]{font:inherit}input[type=text],input[type=password]{width:100%;background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px;color:var(--text);margin:4px 0}input[type=submit]{background:var(--blue);color:white;border:0;border-radius:12px;padding:12px;width:100%;font-weight:650;cursor:pointer}\\
.speed-card{margin-top:14px;padding:17px;border:1px solid var(--line);border-radius:20px;background:var(--card);box-shadow:0 2px 12px rgba(20,30,50,.035)}.speed-title{font-size:1rem;font-weight:700;margin-bottom:4px}.speed-note{font-size:.83rem;color:var(--muted);margin-bottom:12px}.speed-card .nav-button{background:var(--blue);border:0;color:#fff}\\
@media(min-width:520px){body{padding:24px}#container{padding:24px}.button-container{grid-template-columns:repeat(3,minmax(0,1fr)}}\\
@media(prefers-reduced-motion:reduce){*,*::before,*::after{transition:none!important;scroll-behavior:auto!important}}\\
</style>\\
</head>\\
<body><div id='container'>\\
<header style='display:flex;align-items:center;gap:12px;margin-bottom:16px'>\\
<a href='/' aria-label='Home' style='display:flex;flex-shrink:0'><img src='/favicon.png' alt='' width='44' height='44' style='border-radius:12px'></a>\\
<div><h1>" INDEX_TITLE "</h1><div>Local router · live status</div></div></header>"
#define INDEX_CHUNK_STATUS_OPEN "<h2>Network status</h2><section class='status-table'><table>"
#define INDEX_CHUNK_STATUS_CLOSE "</table></section>"
#if !CONFIG_ETH_UPLINK
#define INDEX_CHUNK_BUTTONS "<nav class='button-container'><a href='/setup' class='nav-button'>Quick setup</a><a href='/scan' class='nav-button'>Wi-Fi scan</a><a href='/config' class='nav-button'>Settings</a></nav><section class='speed-card'><div class='speed-title'>Internet speed test</div><div class='speed-note'>Measure your connection directly from this device.</div><a class='nav-button' href='https://www.airtel.in/speedtest/' target='_blank' rel='noopener noreferrer'>Open Airtel Speed Test</a></section>"
#else
#define INDEX_CHUNK_BUTTONS "<nav class='button-container'><a href='/config' class='nav-button'>Settings</a></nav>"
#endif
#define INDEX_CHUNK_TAIL "<div style='margin-top:20px;padding-top:12px;border-top:1px solid var(--line);text-align:center;color:var(--muted);font-size:.72rem;font-family:monospace'>v%s · Build: %s %s · ESP-IDF: " IDF_VER "</div></div></body></html>"
