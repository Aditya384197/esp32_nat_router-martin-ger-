/* Getting Started page templates */
#include "router_config.h"

#if !CONFIG_ETH_UPLINK
/* Getting Started Page */
#define SETUP_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=0'>\
<meta charset='UTF-8'>\
<title>Getting Started</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
:root{color-scheme:light;--bg:#f2f3f7;--card:#fff;--text:#17181c;--muted:#737782;--line:#e5e7ec;--blue:#1677ff;--red:#e5484d}\
,*{box-sizing:border-box;margin:0;padding:0}\
,body{font-family:-apple-system,BlinkMacSystemFont,'SF Pro Display','Segoe UI',sans-serif;background:var(--bg);color:var(--text);padding:16px;min-height:100vh;line-height:1.45;letter-spacing:-.01em}\
,#container{max-width:900px;margin:0 auto;padding:20px;background:var(--card);border:1px solid var(--line);border-radius:22px;box-shadow:0 8px 30px rgba(20,30,50,.06)}\
,h1,h2,h3{color:var(--text);font-weight:700;letter-spacing:-.035em;text-shadow:none;margin:0 0 12px}\
,h2{font-size:1.08rem;margin:22px 0 10px;padding-bottom:8px;border-bottom:1px solid var(--line)}h3{font-size:.96rem;margin-top:14px}\
,a{color:var(--blue)}\
,table{width:100%;border-collapse:collapse}td{padding:9px 7px;vertical-align:top}td:first-child{color:var(--muted);font-size:.88rem;padding-right:10px}\
,.data-table,.status-table,.acl-section{width:100%;border-collapse:collapse;margin:12px 0;background:#f8f9fb;border:1px solid var(--line);border-radius:16px;overflow:hidden}\
,.data-table thead{background:#edf2fa}.data-table th{padding:10px;text-align:left;color:#34363c;font-size:.86rem}.data-table td,.status-table td{padding:10px;border-bottom:1px solid var(--line);font-size:.88rem}.data-table tbody tr:last-child td,.status-table tr:last-child td{border-bottom:0}\
,input[type=text],input[type=password],input[type=number],select,textarea{width:100%;background:#f8f9fb;border:1px solid var(--line);border-radius:12px;color:var(--text);padding:11px;font-size:.92rem}\
,input[type=checkbox],input[type=radio]{accent-color:var(--blue)}input:focus,select:focus,textarea:focus{outline:none;border-color:var(--blue);box-shadow:0 0 0 3px rgba(22,119,255,.12)}\
,.ok-button,.nav-link,.nav-button,.connect-button,.select-button,.green-button,.modal-box button{background:var(--blue);color:white;border:0;border-radius:12px;box-shadow:none;padding:11px 16px;text-decoration:none;cursor:pointer}\
,.red-button,.orange-button{background:var(--red);color:white;border:0;border-radius:10px;box-shadow:none;padding:6px 10px;text-decoration:none;cursor:pointer}\
,.section,.acl-section{margin-bottom:16px;padding:14px;border-radius:16px}.modal-overlay{display:none;position:fixed;inset:0;background:rgba(0,0,0,.45);z-index:1000;justify-content:center;align-items:center}.modal-overlay.show{display:flex}.modal-box{background:white;border:1px solid var(--line);border-radius:18px;padding:24px;max-width:400px;text-align:center;box-shadow:0 16px 45px rgba(0,0,0,.12)}.modal-box h3{color:var(--red)}.modal-box p{color:var(--text);margin-bottom:20px}\
,.signal-bars{display:inline-flex;align-items:flex-end;gap:2px;height:16px;vertical-align:middle}.signal-bars .bar{width:4px;border-radius:2px;background:#d8dbe2}.signal-bars .bar.active.signal-excellent{background:#20a66a}.signal-bars .bar.active.signal-good{background:#8bc34a}.signal-bars .bar.active.signal-fair{background:#ffc107}.signal-bars .bar.active.signal-weak{background:#ff9800}.signal-bars .bar.active.signal-poor{background:#e5484d}.refresh-note,.stats,small{color:var(--muted);font-size:.84rem}\
,@media(max-width:600px){body{padding:8px}#container{padding:14px;border-radius:18px}.data-table{display:block;overflow-x:auto}.data-table th,.data-table td{padding:8px 5px;font-size:.78rem}td:first-child{width:35%;font-size:.8rem}input[type=text],input[type=password],input[type=number],select,textarea{font-size:.9rem;padding:10px}}\
,@media(prefers-reduced-motion:reduce){*,*::before,*::after{transition:none!important;animation:none!important}}\
</style>\
<body>\
<div id='container'>\
<div style='display: flex; align-items: center; margin-bottom: 0.5rem;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>Getting Started</h1>\
</div>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('ap_ssid=') !== -1 || (qs.indexOf('ssid=') !== -1 && qs.indexOf('password=') !== -1)) {\
document.getElementById('container').style.display = 'none';\
document.body.innerHTML ='<div id=\"container\"><h1>Getting Started</h1><p style=\"text-align:center; margin: 2rem 0; color: #00d9ff;\">Settings saved! Rebooting...</p></div>';\
setTimeout(\"location.href = '/'\", 10000);\
}\
</script>"

/* Setup form - uses: safe_ap_ssid, safe_ssid, sta_open checked */
#define SETUP_CHUNK_FORM "\
<form action='/setup' method='GET'>\
<h2>Access Point</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ap_ssid' value='%s' placeholder='Hotspot name'/></td></tr>\
<tr><td>Password</td><td><input type='password' name='ap_password' placeholder='unchanged'/></td></tr>\
</table>\
<h2>Uplink (Internet)</h2>\
<table>\
<tr><td>SSID</td><td><input type='text' name='ssid' value='%s' placeholder='WiFi network'/></td></tr>\
<tr><td>Password</td><td><input type='password' id='sta_pw' name='password' placeholder='unchanged' oninput=\"document.getElementById('sta_op').checked=false;\"/></td></tr>\
<tr><td></td><td><input type='checkbox' id='sta_op' name='sta_open' value='1' %s onchange=\"if(this.checked)document.getElementById('sta_pw').value='';\"> <span style='color:#888;font-size:0.85rem;'>Open network (no password)</span></td></tr>\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>\
<div style='margin-top: 1.5rem; text-align: center;'>\
<a href='/scan' class='nav-link'>📡 WiFi Scan</a>\
<a href='/' class='nav-link'>🏠 Home</a>\
</div>\
</div>\
</body>\
</html>"
#endif /* !CONFIG_ETH_UPLINK */
