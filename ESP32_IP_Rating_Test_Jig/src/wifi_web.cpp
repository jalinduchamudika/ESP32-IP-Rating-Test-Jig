#include "wifi_web.h"
#include "config.h"
#include "shared_state.h"
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);

static const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Test Jig</title>
<style>
body{margin:0;padding:14px;min-height:100vh;color:#e8f1ff;font-family:Arial,sans-serif;background:#0a1020}
.wrap{max-width:640px;margin:auto}
.banner{text-align:center;padding:16px;border-radius:16px;margin-bottom:12px;background:#151f45;border:1px solid #3b4a86}
.banner h1{margin:0;font-size:24px;letter-spacing:2px;color:#00e5ff}
.status{display:flex;align-items:center;justify-content:center;gap:10px;padding:14px;border-radius:14px;font-size:20px;font-weight:700;margin-bottom:12px;background:#333}
.dot{width:16px;height:16px;border-radius:50%;background:#777}
.run{background:#0f3a2a}.run .dot{background:#00e676;box-shadow:0 0 12px #00e676}
.pause{background:#4a3a0a}.pause .dot{background:#ffc107;box-shadow:0 0 12px #ffc107}
.alarm{display:none;text-align:center;padding:14px;border-radius:14px;margin-bottom:12px;font-size:19px;font-weight:800;background:#ff1744;animation:p .8s infinite}
@keyframes p{50%{opacity:.45}}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
.card{padding:14px;border-radius:14px;background:#111a2b;border:1px solid #26335a}
.lbl{font-size:12px;color:#9fb3d9}.val{font-size:28px;font-weight:700;margin-top:4px;color:#00e5ff}
.row{display:flex;gap:8px;margin-bottom:10px}
button{flex:1;padding:14px;font-size:17px;font-weight:600;color:#fff;border:0;border-radius:12px;background:#2f5fe0}
button.go{background:#00a844}button.stop{background:#d50000}button.zero{background:#ff5a3c}button.alt{background:#2b3547}
input{flex:2;width:100%;padding:12px;font-size:18px;text-align:center;border-radius:12px;border:1px solid #33415c;background:#0d1424;color:#fff}
.small{font-size:12px;color:#7f93b8;text-align:center;margin-top:8px}
button.mode{background:#7c4dff}
.bar{height:20px;background:#1b2740;border-radius:10px;overflow:hidden;margin-top:6px}
.fill{height:100%;width:0;background:#00e5ff;transition:width .4s}
</style></head><body><div class="wrap">
<div class="banner"><h1 id="name">TEST JIG</h1></div>
<div id="status" class="status"><span class="dot"></span><span id="stext">CONNECTING...</span></div>
<div id="alarm" class="alarm">FLOW OVER LIMIT - ADJUST WATER FLOW</div>
<div id="mode" class="card" style="display:none;margin-bottom:12px">
<div class="lbl" id="mname">MODE</div>
<div class="val" id="mtext" style="font-size:22px">--</div>
<div class="lbl" id="mtime" style="margin-top:8px">--</div>
<div class="bar"><div class="fill" id="mfill"></div></div>
</div>
<div class="grid">
<div class="card"><div class="lbl">MOTOR RPM</div><div class="val" id="rpm">--</div></div>
<div class="card"><div class="lbl">SET RPM</div><div class="val" id="set">--</div></div>
<div class="card"><div class="lbl">ROLL (DEG)</div><div class="val" id="roll">--</div></div>
<div class="card"><div class="lbl">PITCH (DEG)</div><div class="val" id="pitch">--</div></div>
<div class="card"><div class="lbl">FLOW (L/MIN)</div><div class="val" id="flow">--</div></div>
<div class="card"><div class="lbl">TOTAL (L)</div><div class="val" id="total">--</div></div>
<div class="card"><div class="lbl">DIRECTION</div><div class="val" id="dir">--</div></div>
<div class="card"><div class="lbl">STEPS SENT</div><div class="val" id="steps">--</div></div>
</div>
<div class="row"><button id="run" class="go" onclick="send('toggle')">START</button></div>
<div class="row"><button class="mode" onclick="send('ip2100')">IP2100: 1 rpm, 10 min</button>
<button class="mode" onclick="send('ip2200')">IP2200: 90&deg; steps, 2.5 min holds</button></div>
<div class="row"><button class="alt" onclick="send('down')">- RPM</button>
<button class="alt" onclick="send('up')">+ RPM</button>
<button class="alt" onclick="send('rev')">Reverse</button></div>
<div class="row"><input id="rpmIn" type="number" step="0.1" placeholder="custom rpm">
<button onclick="setRpm()">Set RPM</button></div>
<div class="row"><button class="zero" onclick="send('zero')">Set Current Angle as Zero</button></div>
<div class="row"><button class="alt" onclick="send('savedef')">Save RPM as startup default</button></div>
<div class="small" id="net"></div>
</div>
<script>
var busy=false;
function $(i){return document.getElementById(i)}
function fmt(t){t=Math.max(0,t);var m=Math.floor(t/60),r=t%60;return (m<10?'0':'')+m+':'+(r<10?'0':'')+r}
function send(m){fetch('/cmd?c='+encodeURIComponent(m)).then(poll).catch(function(){})}
function setRpm(){var v=$('rpmIn').value;if(v!=='')send('rpm:'+v)}
function poll(){
 if(busy)return;busy=true;
 fetch('/status').then(function(r){return r.json()}).then(function(s){busy=false;show(s)})
 .catch(function(){busy=false;$('status').className='status';$('stext').textContent='NO CONNECTION'});
}
function show(s){
 $('name').textContent=s.name;document.title=s.name;
 $('status').className='status '+(s.jig?'run':'pause');
 $('stext').textContent='TEST JIG: '+(s.jig?'ON':'OFF')+'  |  '+(s.alarm?'FLOW ALERT':(s.mode?'MODE '+s.mname:s.state));
 $('alarm').style.display=s.alarm?'block':'none';
 $('rpm').textContent=s.rpm.toFixed(1);
 $('set').textContent=s.set.toFixed(1);
 $('roll').textContent=s.imu?s.roll:'n/a';
 $('pitch').textContent=s.imu?s.pitch:'n/a';
 $('flow').textContent=s.flow.toFixed(2);
 $('total').textContent=s.total.toFixed(2);
 $('dir').textContent=s.dir;
 $('steps').textContent=s.steps;
 var b=$('run');b.textContent=s.jig?(s.mode?'STOP MODE':'STOP'):'START';b.className=s.jig?'stop':'go';
 $('net').textContent=s.ip;
 var m=$('mode');
 if(s.mode){m.style.display='block';
  $('mname').textContent='MODE '+s.mname+(s.mode==2?'  -  HOLD TIMER':(s.mtext.indexOf('Starting')==0?'  -  COUNTDOWN':'  -  RUN TIMER'));
  $('mtext').textContent=s.mtext;
  $('mtime').textContent=s.mtot?(fmt(s.mel)+' / '+fmt(s.mtot)+'    (left '+fmt(s.mtot-s.mel)+')'):'turning...';
  $('mfill').style.width=s.mpct+'%';}
 else m.style.display='none';
}
setInterval(poll,500);poll();
</script></body></html>
)rawliteral";

static void buildJson(char* out, size_t len) {
  char mt[48];
  modeTextBuf(mt, sizeof(mt));
  snprintf(out, len,
    "{\"name\":\"%s %s\",\"jig\":%s,\"state\":\"%s\",\"rpm\":%.2f,\"set\":%.1f,\"dir\":\"%s\","
    "\"imu\":%s,\"roll\":%.1f,\"pitch\":%.1f,\"flow\":%.2f,\"total\":%.3f,\"alarm\":%s,"
    "\"steps\":%lu,\"ip\":\"%s\","
    "\"mode\":%u,\"mname\":\"%s\",\"mtext\":\"%s\",\"mel\":%lu,\"mtot\":%lu,\"mpct\":%d}",
    JIG_LINE1, JIG_LINE2, runEnabled ? "true" : "false", stateText(),
    (float)actualRpm, (float)setRpm, wantFwd ? "CW" : "CCW",
    (imuOk && imuReadOk) ? "true" : "false", (float)rollShown, (float)pitchShown,
    (float)flowRate, (float)flowTotalL, flowAlarm ? "true" : "false",
    (unsigned long)stepCount, currentIp().c_str(),
    (unsigned)modeActive, modeActive == 1 ? "IP2100" : (modeActive == 2 ? "IP2200" : ""), mt,
    (unsigned long)modeElapsedS, (unsigned long)modeTotalS, (int)modePct);
}

void webTask(void* arg) {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/status", []() {
    char out[640];
    buildJson(out, sizeof(out));
    server.send(200, "application/json", out);
  });
  server.on("/cmd", []() {
    String c = server.arg("c");
    char buf[24];
    c.toCharArray(buf, sizeof(buf));
    command(buf);
    server.send(200, "text/plain", "ok");
  });
  server.begin();

  Serial.print(F("Access Point active: "));
  Serial.print(AP_SSID);
  Serial.print(F("  Dashboard at http://"));
  Serial.println(WiFi.softAPIP());

  bool wasConnected = false;
  for (;;) {
    server.handleClient();
    bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected && !wasConnected) {
      Serial.print(F("Connected to Wi-Fi, Dashboard at http://"));
      Serial.println(WiFi.localIP());
    }
    wasConnected = connected;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
