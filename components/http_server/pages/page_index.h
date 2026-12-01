/* Lightweight mobile-first dashboard template. Dynamic status/auth chunks remain in http_server.c. */
#include "router_config.h"
#if CONFIG_ETH_UPLINK
#define INDEX_TITLE "ESP32 NAT Router"
#else
#define INDEX_TITLE "ESP32 NAT Router"
#endif
#define INDEX_CHUNK_HEAD "<!doctype html>\
<html lang='en'>\
<head>\
<meta charset='UTF-8'>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1'>\
<title>" INDEX_TITLE "</title>\
<link rel='icon' href='/favicon.png'>\
<style>\
:root{color-scheme:dark;--bg:#0b1220;--panel:#121d2d;--panel2:#18263a;--line:#26374d;--text:#e9f0fa;--muted:#8fa2ba;--accent:#54baff;--good:#42d6a0;--bad:#ff747d}\
*{box-sizing:border-box;margin:0;padding:0}\
body{font-family:system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;background:var(--bg);color:var(--text);min-height:100vh;padding:16px;line-height:1.5}\
#container{width:100%;max-width:680px;margin:0 auto;padding:18px;background:var(--panel);border:1px solid var(--line);border-radius:20px}\
h1{font-size:1.35rem;font-weight:650;letter-spacing:-.02em;color:var(--text);margin:0}h2{font-size:1rem;font-weight:600;color:var(--text);margin:20px 0 12px}\
.status-table{background:var(--panel2);border:1px solid var(--line);border-radius:14px;padding:10px;margin:12px 0}\
.status-table table{width:100%;border-collapse:collapse}\
.status-table td{padding:10px 8px;font-size:.92rem;border-bottom:1px solid rgba(255,255,255,.045);overflow-wrap:anywhere}\
.status-table tr:last-child td{border-bottom:0}\
.status-table td:first-child{color:var(--muted);width:42%;text-align:left;padding-right:10px;font-size:.84rem}\
.status-table td:last-child{color:var(--text);font-weight:550}\
.button-container{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:16px 0 4px}\
.nav-button{background:var(--panel2);border:1px solid var(--line);border-radius:12px;color:var(--text);text-decoration:none;text-align:center;padding:13px 10px;font-size:.9rem;font-weight:600;display:flex;align-items:center;justify-content:center;min-height:48px;transition:background .15s,border-color .15s,transform .15s}\
.nav-button:hover{background:#203650;border-color:#3d6386}.nav-button:active{transform:scale(.985)}\
a{color:var(--accent)}button,input[type=submit]{font:inherit}input[type=text],input[type=password]{width:100%;background:#0e1827;border:1px solid var(--line);border-radius:10px;padding:12px;color:var(--text);margin:4px 0}\
input[type=submit]{background:#2478d0;color:white;border:0;border-radius:10px;padding:12px;width:100%;font-weight:600;cursor:pointer}\
@media(min-width:520px){body{padding:24px}#container{padding:24px}.button-container{grid-template-columns:repeat(3,minmax(0,1fr))}}\
@media(prefers-reduced-motion:reduce){*,*::before,*::after{transition:none!important;scroll-behavior:auto!important}}\
</style>\
</head>\
<body><div id='container'>\
<header style='display:flex;align-items:center;gap:12px;margin-bottom:16px'>\
<a href='/' aria-label='Home' style='display:flex;flex-shrink:0'><img src='/favicon.png' alt='' width='44' height='44' style='border-radius:12px'></a>\
<div><h1>" INDEX_TITLE "</h1><div style='color:var(--muted);font-size:.82rem'>Compact network dashboard</div></div></header>"
#define INDEX_CHUNK_STATUS_OPEN "<h2>Network status</h2><section class='status-table'><table>"
#define INDEX_CHUNK_STATUS_CLOSE "</table></section>"
#if !CONFIG_ETH_UPLINK
#define INDEX_CHUNK_BUTTONS "<nav class='button-container'><a href='/setup' class='nav-button'>Quick setup</a><a href='/scan' class='nav-button'>Wi-Fi scan</a><a href='/config' class='nav-button'>Settings</a></nav><section style='margin-top:14px;padding:16px;border:1px solid var(--line);border-radius:16px;background:var(--panel2)'><div style='font-size:1rem;font-weight:600;margin-bottom:4px'>Internet Speed Test</div><div style='font-size:.82rem;color:var(--muted);margin-bottom:12px'>Test this device through your router using Cloudflare</div><a class='nav-button' href='https://speed.cloudflare.com/' target='_blank' rel='noopener noreferrer'>Start Speed Test</a></section>"
#else
#define INDEX_CHUNK_BUTTONS "<nav class='button-container'><a href='/config' class='nav-button'>Settings</a></nav>"
#endif
#define INDEX_CHUNK_TAIL "<div style='margin-top:20px;padding-top:12px;border-top:1px solid var(--line);text-align:center;color:var(--muted);font-size:.72rem;font-family:monospace'>v%s · Build: %s %s · ESP-IDF: " IDF_VER " · <a href='https://github.com/martin-ger/esp32_nat_router' target='_blank' rel='noopener'>Upstream source</a></div></div></body></html>"
