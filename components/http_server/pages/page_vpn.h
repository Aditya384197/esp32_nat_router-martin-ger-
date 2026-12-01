/* VPN page templates */
/* VPN Page - Chunked for streaming */
#define VPN_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=0'>\
<meta charset='UTF-8'>\
<title>WireGuard VPN</title>\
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
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;'>\
<div style='display: flex; align-items: center;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>WireGuard VPN</h1>\
</div>"

#define VPN_CHUNK_MID "\
</div>\
<script>\
var qs = window.location.search.substr(1);\
if (qs.indexOf('vpn_enabled=') !== -1 || qs.indexOf('vpn_privkey=') !== -1) {\
document.getElementById('container').style.display = 'none';\
document.body.innerHTML ='<div id=\"container\"><h1>WireGuard VPN</h1><p style=\"text-align:center; margin: 2rem 0; color: #00d9ff;\">Settings saved! Rebooting...</p></div>';\
setTimeout(\"location.href = '/'\", 10000);\
}\
</script>"

/* Import section - paste a standard WireGuard .conf */
#define VPN_CHUNK_IMPORT "\
<h2>Import Config</h2>\
<p style='color:#888; font-size:0.85rem; margin-bottom:0.5rem;'>Paste a WireGuard .conf. The fields below are filled and the device reboots.</p>\
<textarea id='wgconf' rows='9' placeholder='[Interface]&#10;PrivateKey = ...&#10;Address = 10.2.0.2/32&#10;DNS = 10.2.0.1&#10;&#10;[Peer]&#10;PublicKey = ...&#10;Endpoint = host:51820&#10;AllowedIPs = 0.0.0.0/0'></textarea>\
<button type='button' class='ok-button' onclick='importWg()'>Import &amp; Reboot</button>\
<div id='wgmsg' style='margin-top:0.5rem; font-size:0.9rem;'></div>\
<script>\
function importWg(){\
var t=document.getElementById('wgconf').value;\
var m=document.getElementById('wgmsg');\
if(!t.trim()){m.style.color='#ff5252';m.textContent='Paste a config first.';return;}\
m.style.color='#00d9ff';m.textContent='Importing...';\
fetch('/api/vpn-import',{method:'POST',body:t}).then(function(r){return r.json();}).then(function(d){\
if(d.ok){m.style.color='#4caf50';m.textContent=d.msg;setTimeout(function(){location.href='/';},10000);}\
else{m.style.color='#ff5252';m.textContent=d.msg||'Import failed';}\
}).catch(function(){m.style.color='#ff5252';m.textContent='Request failed';});\
}\
</script>"

/* VPN form - static wrapper (no format strings) */
#define VPN_CHUNK_FORM_OPEN "\
<h2>Configuration</h2>\
<form action='/vpn' method='GET'>\
<table>"

#define VPN_CHUNK_FORM_CLOSE "\
<tr><td></td><td><input type='submit' value='Save &amp; Reboot' class='ok-button'/></td></tr>\
</table>\
</form>"

/* Page footer - emitted after the import section */
#define VPN_CHUNK_PAGE_END "\
<div style='margin-top: 1.5rem; text-align: center;'>\
<a href='/' style='padding: 0.6rem 1.5rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.9rem; font-weight: 600;'>Home</a>\
</div>\
</div>\
</body>\
</html>"

