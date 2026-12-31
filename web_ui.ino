// ============================================================
// Web-UI – Konfigurations-Seite und AJAX-Endpoints (Port 80)
// ============================================================

#include <WebServer.h>
#include <Update.h>

WebServer server(80);

// --- HTML-Seite als PROGMEM ---
const char CONFIG_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="de"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Sopobihocam</title>
<style>
:root{--bg:#eef1ec;--f:#fbfcfa;--t:#1c2a26;--t2:#566860;--l:#d0d9d2;--a:#2f66b3;--ac:#fff;--w:#e8b520;--bad:#b3362f}
@media(prefers-color-scheme:dark){:root{--bg:#121a17;--f:#1a2420;--t:#e6eee9;--t2:#9fb0a8;--l:#2c3a34;--a:#6ea3ec;--ac:#0f1a14;--bad:#ef7d75}}
*{box-sizing:border-box;margin:0}
body{font:16px/1.4 system-ui,sans-serif;background:var(--bg);color:var(--t);max-width:600px;margin:0 auto;padding:0 14px 96px}
header{display:flex;justify-content:space-between;align-items:center;padding:14px 2px 8px}
h1{font-size:20px}
.mode{font-size:13px;padding:4px 10px;border-radius:99px;background:var(--f);border:1px solid var(--l)}
.tabs{display:flex;position:sticky;top:0;z-index:5;background:var(--bg);border-bottom:1px solid var(--l)}
.tabs button{flex:1;min-height:46px;border:0;background:none;color:var(--t2);font:inherit;font-weight:600;border-bottom:3px solid transparent;cursor:pointer}
.tabs button[aria-selected=true]{color:var(--t);border-color:var(--a)}
.p{display:none;padding-top:14px}.p.on{display:block}
.view{position:relative;aspect-ratio:4/3;background:#000;border-radius:14px;overflow:hidden}
.view img{width:100%;height:100%;object-fit:contain;display:block}
#chip{position:absolute;left:10px;top:10px;font-size:13px;padding:3px 10px;border-radius:99px;background:rgba(0,0,0,.7);color:#fff}
.card{background:var(--f);border:1px solid var(--l);border-radius:12px;padding:2px 14px 6px;margin:12px 0}
.card h2{font-size:15px;padding:12px 0 4px}
.r{display:flex;justify-content:space-between;gap:14px;padding:10px 0;border-top:1px solid var(--l)}
.r span{color:var(--t2)}.r b{font-weight:600;text-align:right;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
label{display:block;font-size:14px;color:var(--t2);margin:12px 0 4px}
input[type=text],input[type=password],input[type=number]{width:100%;min-height:48px;padding:8px 12px;font:inherit;color:var(--t);background:var(--bg);border:1px solid var(--l);border-radius:10px}
:focus-visible{outline:3px solid var(--a);outline-offset:2px}
.hint{font-size:13px;color:var(--t2);margin-top:4px}
.b{display:flex;align-items:center;justify-content:center;min-height:48px;padding:0 16px;margin:10px 0;border-radius:10px;border:1px solid var(--l);background:var(--bg);color:var(--t);font:inherit;font-weight:600;cursor:pointer;text-decoration:none;width:100%}
.b.pri{background:var(--a);color:var(--ac);border-color:var(--a)}
.two{display:flex;gap:10px}.two>*{flex:1}
.sw{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:12px 0}
.swb{flex:none;width:68px;height:40px;border-radius:20px;border:1px solid var(--l);background:var(--bg);position:relative;cursor:pointer;padding:0;transition:background .15s}
.swb::after{content:"";position:absolute;top:3px;left:3px;width:32px;height:32px;border-radius:50%;background:var(--t2);transition:transform .15s}
.swb[aria-checked=true]{background:var(--w);border-color:var(--w)}
.swb[aria-checked=true]::after{transform:translateX(28px);background:#1c2a26}
#irt{font-weight:600;margin-right:10px}
.chk{display:flex;align-items:center;gap:12px;min-height:44px;margin:0;font-size:16px;color:var(--t)}
.chk input{width:22px;height:22px;accent-color:var(--a)}
.note{border-left:4px solid var(--w);background:var(--f);padding:10px 12px;border-radius:0 10px 10px 0;margin:12px 0}
.note a{color:var(--a)}
.res{min-height:1.3em;font-size:14px;margin-bottom:8px}
#bar{position:fixed;left:0;right:0;bottom:0;background:var(--bg);border-top:1px solid var(--l);padding:10px 14px}
#bar.h{display:none}
#bar div{max-width:600px;margin:0 auto;display:flex;gap:12px;align-items:center}
#bar .b{width:auto;min-width:130px;margin:0}
#msg{flex:1;font-size:14px}
progress{width:100%;height:10px;accent-color:var(--a)}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<header><h1>Sopobihocam</h1><span class="mode">%MODE_SHORT%</span></header>
<nav class="tabs" role="tablist">
<button id="t0" role="tab" aria-selected="true" onclick="tab(0)">Live</button>
<button id="t1" role="tab" aria-selected="false" onclick="tab(1)">Zeitplan</button>
<button id="t2" role="tab" aria-selected="false" onclick="tab(2)">Mail</button>
<button id="t3" role="tab" aria-selected="false" onclick="tab(3)">System</button>
</nav>

<section id="p0" class="p on">
<div class="view"><img id="preview" alt="Live-Bild aus dem Nistkasten"><span id="chip">Verbinde …</span></div>
<div class="note" style="display:%SETUP_HINT_DISPLAY%"><b>Noch kein WLAN eingerichtet.</b><br>Trag die WLAN-Daten unter <a href="#" onclick="tab(3);return false">System</a> ein, damit die Kamera ins Heimnetz findet.</div>
<div class="card"><div class="sw"><div><b>Infrarot-Licht</b><div class="hint">Leuchtet, solange die Kamera wach ist.</div></div>
<div><span id="irt"></span><button id="ir" class="swb" role="switch" aria-checked="%IR_ON%" aria-label="Infrarot-Licht" onclick="irToggle()"></button></div></div>
<div class="sw"><div><b>Nachtsicht</b><div class="hint">Belichtet länger: heller und ruhiger im Dunkeln, aber halbe Bildrate und unschärfer bei Bewegung.</div></div>
<div><span id="nvt"></span><button id="nv" class="swb" role="switch" aria-checked="%NIGHT_ON%" aria-label="Nachtsicht" onclick="nvToggle()"></button></div></div></div>
<div class="card"><h2>Zustand</h2>
<div class="r"><span>Akku</span><b id="batt">…</b></div>
<div class="r"><span>Uhrzeit</span><b id="clock">…</b></div>
<div class="r"><span>Netz</span><b>%NET_LABEL%</b></div>
<div class="r"><span>WLAN-Signal</span><b id="sig">…</b></div>
<div class="r"><span>Modus</span><b>%MODE_LABEL%</b></div></div>
<a class="b" id="stream" href="#" target="_blank">Stream in neuem Tab öffnen</a>
</section>

<section id="p1" class="p">
<div class="card"><h2>Betriebsmodus</h2>
<div class="r"><span>Aktuell</span><b>%MODE_LABEL%</b></div>
<div class="sw"><div><b>Intervall-Modus</b><div class="hint" id="mh"></div></div>
<div><span id="mdt"></span><button id="md" class="swb" role="switch" aria-checked="%MODE_ON%" aria-label="Intervall-Modus" onclick="modeToggle()"></button></div></div>
<div class="res" id="dmr"></div></div>
<div class="card"><h2>Wachphasen</h2>
<label for="wait_for_client">Warten auf Besucher (Sekunden)</label>
<input type="number" inputmode="numeric" id="wait_for_client" value="%WAIT_CLIENT%" min="5" max="120">
<div class="hint">Solange bleibt die Kamera nach dem Aufwachen wach. Erlaubt: 5 bis 120.</div>
<label for="sleep_interval">Schlafdauer zwischen zwei Checks (Sekunden)</label>
<input type="number" inputmode="numeric" id="sleep_interval" value="%SLEEP_IVL%" min="10" max="3600">
<div class="hint">Erlaubt: 10 bis 3600.</div></div>
<div class="card"><h2>Nachtruhe</h2>
<div class="two"><div><label for="sleep_start_h">Aktiv ab (Uhr)</label>
<input type="number" inputmode="numeric" id="sleep_start_h" value="%SLEEP_START_H%" min="0" max="23"></div>
<div><label for="sleep_end_h">Aktiv bis (Uhr)</label>
<input type="number" inputmode="numeric" id="sleep_end_h" value="%SLEEP_END_H%" min="0" max="23"></div></div>
<div class="hint">„Ab“ muss vor „bis“ liegen. Außerhalb schläft die Kamera bis zum Morgen.</div></div>
<div class="card"><h2>Akku</h2>
<label for="batt_min_v">Warnung unter (Volt)</label>
<input type="number" inputmode="decimal" id="batt_min_v" value="%BATT_MIN%" step="0.1" min="2.5" max="4.2">
<div id="bw" style="display:%BATT_WARN_DISPLAY%"><div class="note">Die Akkuwarnung wurde schon gesendet.</div>
<button class="b" onclick="resetFlag()">Warnung zurücksetzen</button><div class="res" id="bwr"></div></div></div>
</section>

<section id="p2" class="p">
<div class="card"><h2>Warn- und Statusmail (SMTP)</h2>
<label for="mail_host">Server</label><input type="text" id="mail_host" value="%MAIL_HOST%" autocapitalize="off">
<label for="mail_port">Port</label><input type="number" inputmode="numeric" id="mail_port" value="%MAIL_PORT%" min="1" max="65535">
<label for="mail_user">Benutzer</label><input type="text" id="mail_user" value="%MAIL_USER%" autocapitalize="off">
<label for="mail_pass">Passwort</label><input type="password" id="mail_pass" value="%MAIL_PASS%">
<label for="mail_to">Empfänger</label><input type="text" id="mail_to" value="%MAIL_TO%" autocapitalize="off">
<label class="chk"><input type="checkbox" id="mail_snapshot" %MAIL_SNAPSHOT%> Schnappschuss mitsenden</label>
<label class="chk"><input type="checkbox" id="mail_log" %MAIL_LOG%> Protokoll mitsenden</label>
<button class="b" onclick="testMail()">Verbindung testen</button><div class="res" id="tmr"></div></div>
<div class="card"><h2>Befehlsmail (IMAP)</h2>
<label for="imap_host">Server</label><input type="text" id="imap_host" value="%IMAP_HOST%" autocapitalize="off">
<label for="imap_port">Port</label><input type="number" inputmode="numeric" id="imap_port" value="%IMAP_PORT%" min="1" max="65535">
<label for="imap_cmd">Betreff zum Umschalten auf Intervall</label><input type="text" id="imap_cmd" value="%IMAP_CMD%" autocapitalize="off">
<div class="hint">Eine Mail mit diesem Betreff an das Konto oben schaltet die Kamera auf Intervall.</div></div>
</section>

<section id="p3" class="p">
<div class="card"><h2>WLAN</h2>
<label for="wifi_ssid">Netzwerkname (SSID)</label><input type="text" id="wifi_ssid" value="%WIFI_SSID%" autocapitalize="off">
<label for="wifi_pass">Passwort</label><input type="password" id="wifi_pass" value="%WIFI_PASS%">
<div class="hint">Neue WLAN-Daten gelten ab dem nächsten Start der Kamera.</div></div>
<div class="card"><h2>Diagnose</h2>
<div class="r"><span>Protokoll</span><b><span id="ls" style="color:inherit">…</span> von %LOG_MAX_KB% KB</b></div>
<div class="two"><a class="b" href="/log">Herunterladen</a><button class="b" onclick="clearLog()">Löschen</button></div>
<div class="res" id="lr"></div></div>
<div class="card"><h2>Firmware</h2>
<div class="r"><span>Version</span><b>%FW_VERSION%</b></div>
<label for="ota_file">Update-Datei (.bin)</label><input type="file" id="ota_file" accept=".bin" style="width:100%;min-height:44px">
<button class="b" onclick="ota()">Hochladen und neu starten</button>
<div id="op" style="display:none"><progress id="ob" value="0" max="100"></progress><div class="res" id="os"></div></div></div>
</section>

<div id="bar" class="h"><div><span id="msg" role="status" aria-live="polite"></span><button class="b pri" onclick="save()">Speichern</button></div></div>

<script>
var $=function(i){return document.getElementById(i)},cur=0,pe=0,pt,w0=$('wifi_ssid').value;
function j(u,o){return fetch(u,o).then(function(r){return r.json()})}
function msg(t,bad){var m=$('msg');m.textContent=t;m.style.color=bad?'var(--bad)':'var(--t)';clearTimeout(msg.h);msg.h=setTimeout(function(){m.textContent=''},5000)}
function res(id,t,bad){var e=$(id);e.textContent=t;e.style.color=bad?'var(--bad)':'var(--t)'}
function tab(n){cur=n;for(var i=0;i<4;i++){$('p'+i).classList.toggle('on',i==n);$('t'+i).setAttribute('aria-selected',i==n)}$('bar').classList.toggle('h',n==0);scrollTo(0,0);pv()}
function pv(){clearTimeout(pt);if(cur!=0||document.hidden)return;var i=new Image();i.onload=function(){$('preview').src=i.src;$('chip').textContent='Live';pe=0;pt=setTimeout(pv,150)};i.onerror=function(){if(++pe>1)$('chip').textContent='Keine Verbindung';pt=setTimeout(pv,1500)};i.src='http://'+location.hostname+':81/jpg?'+Date.now()}
document.addEventListener('visibilitychange',pv);
function irShow(){$('irt').textContent=$('ir').getAttribute('aria-checked')=='true'?'An':'Aus'}
function irToggle(){var b=$('ir'),on=b.getAttribute('aria-checked')!='true';b.setAttribute('aria-checked',on);irShow();j('/led?brightness='+(on?100:0)).catch(function(){b.setAttribute('aria-checked',!on);irShow()})}
function nvShow(){$('nvt').textContent=$('nv').getAttribute('aria-checked')=='true'?'An':'Aus'}
function nvToggle(){var b=$('nv'),on=b.getAttribute('aria-checked')!='true';b.setAttribute('aria-checked',on);nvShow();j('/night?on='+(on?1:0)).catch(function(){b.setAttribute('aria-checked',!on);nvShow()})}
function st(){j('/battery').then(function(d){$('nv').setAttribute('aria-checked',!!d.night);nvShow();var v=d.voltage;$('batt').textContent=v<1?'Kein Akku (USB)':v.toFixed(2).replace('.',',')+' V'+(d.percent>=0?' · '+d.percent+' %':'')+' · '+(d.charging?'lädt':d.usb?'voll':'entlädt')}).catch(function(){});j('/time').then(function(d){$('clock').textContent=d.time;$('sig').textContent=d.signal<0?'kein Heimnetz':d.signal+' % · '+(d.signal>=50?'gut':d.signal>=25?'mäßig':'schwach')}).catch(function(){})}
var F=['wifi_ssid','wifi_pass','wait_for_client','sleep_interval','batt_min_v','mail_host','mail_port','mail_user','mail_pass','mail_to','sleep_start_h','sleep_end_h','imap_host','imap_port','imap_cmd'];
function save(){var p=new URLSearchParams();for(var k=0;k<F.length;k++){var e=$(F[k]);if(!e.checkValidity()){var l=document.querySelector('label[for='+F[k]+']');tab(+e.closest('.p').id.slice(1));e.focus();msg('Bitte prüfen: '+(l?l.textContent:F[k])+(e.min!==''?' (erlaubt: '+e.min+' bis '+e.max+')':''),1);return}p.append(F[k],e.value)}
p.append('mail_snapshot',$('mail_snapshot').checked?'1':'0');p.append('mail_log',$('mail_log').checked?'1':'0');
j('/save',{method:'POST',body:p}).then(function(d){msg(d.ok?'Gespeichert.'+($('wifi_ssid').value!=w0?' WLAN gilt ab dem nächsten Start.':''):(d.error||'Speichern fehlgeschlagen'),!d.ok);if(d.ok)w0=$('wifi_ssid').value}).catch(function(){msg('Keine Verbindung zur Kamera',1)})}
function modeShow(){var on=$('md').getAttribute('aria-checked')=='true';$('mdt').textContent=on?'Intervall':'Täglich';$('mh').textContent=on?'Die Kamera wacht alle '+$('sleep_interval').value+' Sekunden auf. Live-Bild und Einstellungen sind erreichbar.':'Die Kamera meldet sich einmal pro Morgen per Mail und schläft sonst.'}
function modeToggle(){var b=$('md'),on=b.getAttribute('aria-checked')!='true';b.setAttribute('aria-checked',on);modeShow();res('dmr','Speichere …');j('/setmode?mode='+(on?1:0)).then(function(d){if(d.ok)res('dmr','Gespeichert. Gilt ab dem nächsten Aufwachen.');else throw 0}).catch(function(){b.setAttribute('aria-checked',!on);modeShow();res('dmr','Umschalten fehlgeschlagen',1)})}
function resetFlag(){j('/resetmailflag').then(function(d){if(d.ok)$('bw').style.display='none';else res('bwr','Fehler',1)}).catch(function(){res('bwr','Keine Verbindung zur Kamera',1)})}
function testMail(){res('tmr','Teste Verbindung …');var p=new URLSearchParams();['mail_host','mail_port','mail_user','mail_pass'].forEach(function(k){p.append(k,$(k).value)});j('/testmail',{method:'POST',body:p}).then(function(d){res('tmr',d.ok?'Verbindung steht.':'Fehlgeschlagen: '+d.error,!d.ok)}).catch(function(){res('tmr','Keine Verbindung zur Kamera',1)})}
function clearLog(){if(!confirm('Protokoll wirklich löschen?'))return;j('/clearlog').then(function(d){res('lr',d.ok?'Protokoll gelöscht.':'Fehler',!d.ok);if(d.ok)$('ls').textContent='0,0'}).catch(function(){res('lr','Keine Verbindung zur Kamera',1)})}
function ota(){var f=$('ota_file');if(!f.files.length){res('os','Bitte zuerst eine .bin-Datei wählen.',1);$('op').style.display='block';return}
var fd=new FormData();fd.append('update',f.files[0]);$('op').style.display='block';res('os','Übertrage …');var x=new XMLHttpRequest();x.open('POST','/update');
x.upload.onprogress=function(e){if(e.lengthComputable){var q=Math.round(e.loaded/e.total*100);$('ob').value=q;res('os',q+' % · '+Math.round(e.loaded/1024)+' von '+Math.round(e.total/1024)+' KB')}};
x.onload=function(){try{var d=JSON.parse(x.responseText);if(d.ok){$('ob').value=100;var s=12;(function c(){res('os','Fertig. Die Kamera startet neu, Seite lädt in '+s+' s.');if(s--)setTimeout(c,1000);else location.reload()})()}else res('os','Fehler: '+(d.error||'unbekannt'),1)}catch(e){res('os','Antwort nicht lesbar',1)}};
x.onerror=function(){res('os','Verbindung beim Upload verloren',1)};x.send(fd)}
$('stream').href='http://'+location.hostname+':81/stream';
irShow();nvShow();modeShow();st();setInterval(st,15000);pv();
setInterval(function(){fetch('/ping').catch(function(){})},%HEARTBEAT_MS%);
fetch('/logsize').then(function(r){return r.json()}).then(function(d){$('ls').textContent=(d.size/1024).toFixed(1).replace('.',',')}).catch(function(){});
</script></body></html>
)rawliteral";

// HTML-Sonderzeichen in Konfigurationswerten maskieren (Werte stehen in value="...")
String hesc(const String &s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '&':  o += "&amp;";  break;
      case '<':  o += "&lt;";   break;
      case '>':  o += "&gt;";   break;
      case '"':  o += "&quot;"; break;
      case '\'': o += "&#39;";  break;
      case '%':  o += "&#37;";  break;   // verhindert Platzhalter-Kollision
      default:   o += c;
    }
  }
  return o;
}

// Platzhalter in HTML ersetzen
String buildConfigPage() {
  String page;
  page.reserve(16384);
  page = String(CONFIG_PAGE);
  // Zahlen und feste Texte (keine Maskierung nötig)
  page.replace("%WAIT_CLIENT%", String(cfg.wait_for_client_s));
  page.replace("%SLEEP_IVL%",   String(cfg.sleep_interval_s));
  page.replace("%BATT_MIN%",         String(cfg.batt_min_v, 1));
  page.replace("%BATT_WARN_DISPLAY%", cfg.mail_sent_flag ? "block" : "none");
  page.replace("%MAIL_PORT%",   String(cfg.mail_port));
  page.replace("%SLEEP_START_H%", String(cfg.sleep_start_h));
  page.replace("%SLEEP_END_H%",   String(cfg.sleep_end_h));
  page.replace("%MAIL_SNAPSHOT%", cfg.mail_snapshot ? "checked" : "");
  page.replace("%MAIL_LOG%",      cfg.mail_log      ? "checked" : "");
  page.replace("%IMAP_PORT%",     String(cfg.imap_port));
  page.replace("%IR_ON%",         cfg.led_brightness > 0 ? "true" : "false");
  page.replace("%NIGHT_ON%",      cfg.night_mode ? "true" : "false");
  page.replace("%MODE_SHORT%",    cfg.mode == 0 ? "Täglich" : "Intervall");
  page.replace("%MODE_LABEL%",    cfg.mode == 0 ? "Täglich (1× pro Tag)"
                                                : "Intervall (alle " + String(cfg.sleep_interval_s) + " s)");
  page.replace("%MODE_ON%",       cfg.mode == 1 ? "true" : "false");
  page.replace("%SETUP_HINT_DISPLAY%", cfg.wifi_ssid.length() == 0 ? "block" : "none");
  page.replace("%HEARTBEAT_MS%",  String(cfg.wait_for_client_s * 1000UL / 3));
  page.replace("%FW_VERSION%",    String(FIRMWARE_VERSION));
  page.replace("%LOG_MAX_KB%",    String(LOG_MAX_SIZE / 1024));
  // Netz: Einrichtungs-WLAN oder Heimnetz
  String net = apMode ? "Einrichtungs-WLAN " + String(AP_SSID) + " · " + WiFi.softAPIP().toString()
                      : WiFi.SSID() + " · " + WiFi.localIP().toString();
  page.replace("%NET_LABEL%",     hesc(net));
  // Freitext aus der Konfiguration (maskiert)
  page.replace("%WIFI_SSID%",   hesc(cfg.wifi_ssid));
  page.replace("%WIFI_PASS%",   hesc(cfg.wifi_pass));
  page.replace("%MAIL_HOST%",   hesc(cfg.mail_host));
  page.replace("%MAIL_USER%",   hesc(cfg.mail_user));
  page.replace("%MAIL_PASS%",   hesc(cfg.mail_pass));
  page.replace("%MAIL_TO%",     hesc(cfg.mail_to));
  page.replace("%IMAP_HOST%",   hesc(cfg.imap_host));
  page.replace("%IMAP_CMD%",    hesc(cfg.imap_cmd));
  return page;
}

// --- Handler ---

void handleRoot() {
  lastClientActivity = millis();
  server.send(200, "text/html", buildConfigPage());
}

void handleSave() {
  lastClientActivity = millis();

  // Eingaben prüfen, bevor etwas übernommen wird
  if (server.arg("sleep_start_h").toInt() >= server.arg("sleep_end_h").toInt()) {
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"Nachtruhe: \u201eAktiv ab\u201c muss vor \u201eAktiv bis\u201c liegen.\"}");
    return;
  }

  cfg.wifi_ssid          = server.arg("wifi_ssid");
  cfg.wifi_pass          = server.arg("wifi_pass");
  cfg.wait_for_client_s  = (uint16_t)server.arg("wait_for_client").toInt();
  cfg.sleep_interval_s   = (uint16_t)server.arg("sleep_interval").toInt();
  cfg.batt_min_v         = server.arg("batt_min_v").toFloat();
  cfg.mail_host          = server.arg("mail_host");
  cfg.mail_port          = (uint16_t)server.arg("mail_port").toInt();
  cfg.mail_user          = server.arg("mail_user");
  cfg.mail_pass          = server.arg("mail_pass");
  cfg.mail_to            = server.arg("mail_to");
  cfg.sleep_start_h      = (uint8_t)constrain(server.arg("sleep_start_h").toInt(), 0, 23);
  cfg.sleep_end_h        = (uint8_t)constrain(server.arg("sleep_end_h").toInt(),   0, 23);
  cfg.mail_snapshot      = server.arg("mail_snapshot") == "1";
  cfg.mail_log           = server.arg("mail_log")      == "1";
  cfg.imap_host          = server.arg("imap_host");
  cfg.imap_port          = (uint16_t)server.arg("imap_port").toInt();
  cfg.imap_cmd           = server.arg("imap_cmd");
  if (cfg.imap_port == 0)          cfg.imap_port = DEFAULT_IMAP_PORT;
  if (cfg.imap_cmd.length() == 0) cfg.imap_cmd  = DEFAULT_IMAP_CMD;
  if (cfg.sleep_start_h >= cfg.sleep_end_h) {
    cfg.sleep_start_h = DEFAULT_SLEEP_START_H;
    cfg.sleep_end_h   = DEFAULT_SLEEP_END_H;
  }

  // Werte begrenzen
  if (cfg.wait_for_client_s <    5) cfg.wait_for_client_s =    5;
  if (cfg.wait_for_client_s >  120) cfg.wait_for_client_s =  120;
  if (cfg.sleep_interval_s  <   10) cfg.sleep_interval_s  =   10;
  if (cfg.sleep_interval_s  > 3600) cfg.sleep_interval_s  = 3600;

  saveConfig();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handlePing() {
  lastClientActivity = millis();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleResetMailFlag() {
  lastClientActivity = millis();
  saveMailSentFlag(false);
  logLine("[MAIL] mail_sent_flag manuell zurückgesetzt\n");
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleTestMail() {
  lastClientActivity = millis();
  String host = server.arg("mail_host");
  int    port = server.arg("mail_port").toInt();
  String user = server.arg("mail_user");
  String pass = server.arg("mail_pass");
  String errorMsg;
  bool ok = testMailConnection(host, port, user, pass, errorMsg);
  lastClientActivity = millis();   // Test blockiert lange: Wach-Timer danach neu starten
  if (ok) {
    server.send(200, "application/json", "{\"ok\":true}");
  } else {
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"" + errorMsg + "\"}");
  }
}

void handleTime() {
  char buf[32];
  getTimeString(buf, sizeof(buf));
  server.send(200, "application/json",
              String("{\"time\":\"") + buf + "\",\"signal\":" + String(wifiSignalPercent()) + "}");
}

void handleBattery() {
  lastClientActivity = millis();
  float v = measureBatteryVoltage();
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json",
              "{\"voltage\":" + String(v, 3) + ",\"percent\":" + String(pmuBatteryPercent()) +
              ",\"charging\":" + (pmuIsCharging() ? "true" : "false") +
              ",\"usb\":" + (pmuVbusPresent() ? "true" : "false") +
              // Für die Viewer-App: Countdown, Nachtruhe und Modus
              ",\"night\":" + (cfg.night_mode ? "true" : "false") +
              ",\"ir\":" + (cfg.led_brightness > 0 ? "true" : "false") +
              ",\"mode\":" + String(cfg.mode) +
              ",\"sleep_interval\":" + String(cfg.sleep_interval_s) +
              ",\"sleep_start\":" + String(cfg.sleep_start_h) +
              ",\"sleep_end\":" + String(cfg.sleep_end_h) + "}");
}

// --- LED-Steuerung ---
void setLedWarmWhite(uint8_t pct) {
  ledCurrentPct = pct;
  irLedSetDuty((uint8_t)(pct * 255UL / 100));
  if (pct > 0) {
    statusLedWrite(20, 0, 0);  // schwaches Rot = Kamera aktiv
  } else {
    statusLedWrite(0, 0, 0);
  }
}

void fadeLed(uint8_t fromPct, uint8_t toPct) {
  if (fromPct == toPct) return;
#ifdef IR_LED_ONOFF
  setLedWarmWhite(toPct);   // nur An/Aus: kein Überblenden
  return;
#endif
  int step = (toPct > fromPct) ? 1 : -1;
  int p = (int)fromPct;
  while (p != (int)toPct) {
    setLedWarmWhite((uint8_t)p);
    delay(40);
    p += step;
  }
  setLedWarmWhite(toPct);
}

void fadeLedOn()  { fadeLed(0, cfg.led_brightness); }
void fadeLedOff() { fadeLed(ledCurrentPct, 0); }

void handleLed() {
  lastClientActivity = millis();
  uint8_t pct = (uint8_t)constrain(server.arg("brightness").toInt(), 0, 100);
  saveLedBrightness(pct);
  setLedWarmWhite(pct);
  server.sendHeader("Access-Control-Allow-Origin", "*");   // auch von der Viewer-App aus
  server.send(200, "application/json",
              "{\"ok\":true,\"brightness\":" + String(pct) + "}");
}

// --- Nachtsicht (auch von der Viewer-App aus, daher CORS-Header) ---
void handleNight() {
  lastClientActivity = millis();
  saveNightMode(server.arg("on") == "1");
  applyNightMode();
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json",
              String("{\"ok\":true,\"night\":") + (cfg.night_mode ? "true" : "false") + "}");
}

// --- Modus umschalten ---
void handleSetMode() {
  lastClientActivity = millis();
  int m = server.arg("mode").toInt();
  if (m < 0 || m > 1) {
    server.send(200, "application/json", "{\"ok\":false,\"error\":\"Ungültiger Modus\"}");
    return;
  }
  cfg.mode = (uint8_t)m;
  saveConfig();
  logLine("[WEB] Modus auf %d gesetzt\n", cfg.mode);
  server.send(200, "application/json", "{\"ok\":true}");
}

// --- OTA-Update ---

void handleOTAUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    logLine("[OTA] Update gestartet: %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      logLine("[OTA] begin() fehlgeschlagen: %s\n", Update.errorString());
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    lastClientActivity = millis();  // Kamera während Upload wach halten
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      logLine("[OTA] write() fehlgeschlagen: %s\n", Update.errorString());
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      logLine("[OTA] Update erfolgreich: %u Bytes\n", upload.totalSize);
    } else {
      logLine("[OTA] end() fehlgeschlagen: %s\n", Update.errorString());
    }
  }
}

void handleOTAResult() {
  if (Update.hasError()) {
    String err = Update.errorString();
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"" + err + "\"}");
  } else {
    server.send(200, "application/json", "{\"ok\":true}");
    delay(500);
    ESP.restart();
  }
}

void setupWebServer() {
  server.on("/",              HTTP_GET,  handleRoot);
  server.on("/ping",          HTTP_GET,  handlePing);
  server.on("/led",           HTTP_GET,  handleLed);
  server.on("/save",          HTTP_POST, handleSave);
  server.on("/battery",       HTTP_GET,  handleBattery);
  server.on("/resetmailflag", HTTP_GET,  handleResetMailFlag);
  server.on("/testmail",      HTTP_POST, handleTestMail);
  server.on("/time",          HTTP_GET,  handleTime);
  server.on("/setmode",       HTTP_GET,  handleSetMode);
  server.on("/night",         HTTP_GET,  handleNight);
  server.on("/update",        HTTP_POST, handleOTAResult, handleOTAUpload);
  server.on("/log",           HTTP_GET,  handleLogDownload);
  server.on("/clearlog",      HTTP_GET,  handleLogClear);
  server.on("/logsize",       HTTP_GET,  handleLogSize);
  server.begin();
  logLine("[WEB] Server gestartet auf Port 80\n");
}
