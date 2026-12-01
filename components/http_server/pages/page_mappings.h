/* Mappings page templates */
#include "router_config.h"

/* Mappings Page (DHCP Reservations + Port Forwarding) */
/* Mappings Page - Chunked for streaming */
#define MAPPINGS_CHUNK_HEAD "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=0'>\
<meta charset='UTF-8'>\
<title>Mappings</title>\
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
<script>\
function fillDhcpForm(mac, ip, name) {\
document.getElementById('dhcp_mac').value = mac;\
document.getElementById('dhcp_ip').value = ip;\
document.getElementById('dhcp_name').value = name;\
document.getElementById('dhcp_mac').scrollIntoView({behavior: 'smooth', block: 'center'});\
}\
</script>\
<body>"

/* After error modal, before logout section */
#define MAPPINGS_CHUNK_MID1 "\
<div id='container'>\
<div style='display: flex; justify-content: space-between; align-items: center; margin-bottom: 0.5rem;'>\
<div style='display: flex; align-items: center;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>Mappings</h1>\
</div>"

/* After logout section, before clients tbody */
#define MAPPINGS_CHUNK_MID2 "\
</div>\
<div class='section'>\
<h2>Connected Clients</h2>\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Device Name</th>\
<th>Traffic (TX / RX)</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* Same header without the Traffic column (used when per-client stats are disabled) */
#define MAPPINGS_CHUNK_MID2_NOSTATS "\
</div>\
<div class='section'>\
<h2>Connected Clients</h2>\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Device Name</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* After clients tbody, before dhcp tbody */
#define MAPPINGS_CHUNK_MID3 "\
</tbody>\
</table>\
</div>\
<div class='section'>\
<h2>DHCP Reservations</h2>"

/* DHCP pool info streamed here */

/* "Allow only known clients" switch, streamed after the pool info:
   MAPPINGS_CHUNK_KNOWN_PRE + ("checked" or "") + MAPPINGS_CHUNK_KNOWN_POST */
#define MAPPINGS_CHUNK_KNOWN_PRE "\
<form action='/mappings' method='GET' style='margin:0.75rem 0;'>\
<input type='hidden' name='set_known' value='1'/>\
<label style='cursor:pointer;'><input type='checkbox' name='known_only' value='1' "

#define MAPPINGS_CHUNK_KNOWN_POST " \
onchange=\"if(!this.checked||confirm('Only clients with a fixed-IP reservation below will be able to connect. Make sure your own device is listed.'))this.form.submit();else this.checked=false;\"> \
Allow only known clients</label> \
<small style='color:#888;'>(MACs with a fixed-IP reservation below; applies to new connections)</small>\
</form>"

#define MAPPINGS_CHUNK_MID3B "\
<table class='data-table'>\
<thead>\
<tr>\
<th>MAC Address</th>\
<th>IP Address</th>\
<th>Name</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

/* After dhcp tbody, before portmap tbody */
#define MAPPINGS_CHUNK_MID4 "\
</tbody>\
</table>\
<h2>Add DHCP Reservation</h2>\
<form action='/mappings' method='GET'>\
<table>\
<tr><td>MAC Address</td><td><input type='text' name='dhcp_mac' id='dhcp_mac' placeholder='AA:BB:CC:DD:EE:FF'/></td></tr>\
<tr><td>IP Address</td><td><input type='text' name='dhcp_ip' id='dhcp_ip' placeholder='192.168.4.100'/></td></tr>\
<tr><td>Name (optional)</td><td><input type='text' name='dhcp_name' id='dhcp_name' placeholder='My Device'/></td></tr>\
<tr><td></td><td><input type='submit' name='dhcp_action' value='Add Reservation' class='ok-button'/>\
<input type='submit' name='dhcp_action' value='Block' class='red-button' style='width:100%;padding:0.75rem 1.5rem;font-size:0.95rem;border-radius:8px;margin-top:0.5rem;' onclick=\"document.getElementById('dhcp_ip').value='0.0.0.0';\"/></td></tr>\
</table>\
</form>\
</div>"

#define MAPPINGS_CHUNK_PORTFWD_HEAD "\
<div class='section'>\
<h2>Port Forwarding</h2>\
<table class='data-table' style='table-layout:fixed;'>\
<thead>\
<tr>\
<th>Interface</th>\
<th>Protocol</th>\
<th>Ext. Port</th>\
<th>Internal IP</th>\
<th>Int. Port</th>\
<th>Action</th>\
</tr>\
</thead>\
<tbody>"

#if CONFIG_ETH_UPLINK
#define PORTMAP_IFACE_OPTIONS "<option value='STA'>ETH (Ethernet)</option><option value='VPN'>VPN</option>"
#else
#define PORTMAP_IFACE_OPTIONS "<option value='STA'>STA (WiFi)</option><option value='VPN'>VPN</option>"
#endif

/* After portmap tbody to end */
#define MAPPINGS_CHUNK_PORTFWD_TAIL "\
</tbody>\
</table>\
<h2>Add Port Forwards</h2>\
<form action='/mappings' method='GET'>\
<table>\
<tr><td>Interface</td><td><select name='iface'>" PORTMAP_IFACE_OPTIONS "</select></td></tr>\
<tr><td>Protocol</td><td><select name='proto'><option value='TCP'>TCP</option><option value='UDP'>UDP</option></select></td></tr>\
<tr><td>External Port</td><td><input type='number' name='ext_port' min='1' max='65535' placeholder='8080'/></td></tr>\
<tr><td>Internal IP</td><td><input type='text' name='int_ip' placeholder='IP or device name'/></td></tr>\
<tr><td>Internal Port</td><td><input type='number' name='int_port' min='1' max='65535' placeholder='80'/></td></tr>\
<tr><td></td><td><input type='submit' name='port_action' value='Add Forward' class='ok-button'/></td></tr>\
</table>\
</form>\
</div>"

#define MAPPINGS_CHUNK_PAGE_FOOTER "\
<div style='margin-top: 2rem; text-align: center;'>\
<a href='/' style='padding: 0.75rem 2rem; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; border: none; border-radius: 8px; text-decoration: none; font-size: 0.95rem; font-weight: 600; cursor: pointer; transition: all 0.3s; box-shadow: 0 4px 15px rgba(102, 126, 234, 0.4); display: inline-block;'>&#127968; Home</a>\
</div>\
</div>\
</body>\
</html>"

