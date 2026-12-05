#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>RC Rover</title>
<style>
* { box-sizing: border-box; }
body {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Arial, sans-serif;
  background: #181a1b;
  color: #e8e8e8;
  margin: 0;
  padding: 14px;
}
.wrap { max-width: 920px; margin: 0 auto; }
header {
  display: flex;
  flex-wrap: wrap;
  justify-content: space-between;
  align-items: center;
  gap: 8px;
  padding-bottom: 12px;
  margin-bottom: 14px;
  border-bottom: 1px solid #333;
}
h1 { font-size: 20px; margin: 0; }
h2 { font-size: 14px; text-transform: uppercase; letter-spacing: 0.5px; color: #aaa; margin: 0 0 10px 0; }
.status { font-size: 13px; color: #aaa; display: flex; flex-wrap: wrap; gap: 12px; }
.status b { color: #fff; }
.grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 12px; }
.col { display: flex; flex-direction: column; gap: 12px; }
.card {
  background: #232629;
  border: 1px solid #383c40;
  border-radius: 8px;
  padding: 14px;
}
.video {
  width: 100%;
  aspect-ratio: 4 / 3;
  max-height: 240px;
  background: #000;
  border-radius: 6px;
  overflow: hidden;
}
.video img {
  width: 100%;
  height: 100%;
  object-fit: contain;
  transform: rotate(90deg) scaleX(-1);
}
.row { display: flex; gap: 8px; margin-top: 8px; }
.row button { flex: 1; }
button {
  background: #33383d;
  color: #fff;
  border: 1px solid #4a5056;
  border-radius: 6px;
  padding: 11px 12px;
  font-size: 14px;
  font-weight: 500;
  cursor: pointer;
  touch-action: manipulation;
  user-select: none;
}
button:hover { background: #3f454b; }
button:active { background: #505860; }
button.active { background: #2e7d32; border-color: #388e3c; }
button.stop { background: #b71c1c; border-color: #c62828; font-weight: 600; }
.dpad {
  display: grid;
  grid-template-columns: repeat(3, 80px);
  grid-template-rows: repeat(3, 54px);
  gap: 8px;
  justify-content: center;
  margin: 4px 0;
}
.dpad button { touch-action: none; padding: 0; font-weight: 600; }
.dist-box {
  display: flex;
  justify-content: space-between;
  align-items: center;
  background: #1a1d20;
  border: 1px solid #333;
  border-radius: 6px;
  padding: 10px 12px;
  margin-bottom: 10px;
  font-size: 15px;
}
.dist-box b { font-size: 18px; color: #fff; }
#msg {
  position: fixed;
  bottom: 12px;
  right: 12px;
  background: #333;
  color: #fff;
  padding: 8px 14px;
  border-radius: 6px;
  font-size: 13px;
  display: none;
}
</style>
</head>
<body>
<div class="wrap">

<header>
  <h1>RC Rover</h1>
  <div class="status">
    <span>Camera: <b id="camStatus">-</b></span>
    <span>Drive: <b id="motor">-</b></span>
    <span>Clients: <b id="clients">-</b></span>
    <span>Uptime: <b id="uptime">-</b></span>
  </div>
</header>

<div class="grid">
  <div class="col">
    <div class="card">
      <h2>Camera</h2>
      <div class="video"><img id="stream" alt="Camera stream" onerror="streamError()"></div>
      <div class="row">
        <button onclick="send('/cam_left')">Pan Left</button>
        <button onclick="send('/cam_center')">Center</button>
        <button onclick="send('/cam_right')">Pan Right</button>
      </div>
      <div class="row">
        <button onclick="loadStream()">Reconnect Stream</button>
      </div>
    </div>

    <div class="card">
      <h2>Drive</h2>
      <div class="dpad">
        <div></div>
        <button onpointerdown="startDrive('/fwd')" onpointerup="stopDrive()" onpointerleave="stopDrive()" onpointercancel="stopDrive()">FWD</button>
        <div></div>
        <button onpointerdown="startDrive('/left')" onpointerup="stopDrive()" onpointerleave="stopDrive()" onpointercancel="stopDrive()">LEFT</button>
        <button class="stop" onclick="stopButton()">STOP</button>
        <button onpointerdown="startDrive('/right')" onpointerup="stopDrive()" onpointerleave="stopDrive()" onpointercancel="stopDrive()">RIGHT</button>
        <div></div>
        <button onpointerdown="startDrive('/back')" onpointerup="stopDrive()" onpointerleave="stopDrive()" onpointercancel="stopDrive()">BACK</button>
        <div></div>
      </div>
    </div>
  </div>

  <div class="col">
    <div class="card">
      <h2>Auto-Pickup</h2>
      <div class="dist-box">
        <span>Ultrasonic Distance</span>
        <b id="distance">-</b>
      </div>
      <button id="autoBtn" style="width:100%" onclick="toggleAuto()">Enable Auto-Pickup</button>
    </div>

    <div class="card">
      <h2>Mechanism & Horn</h2>
      <div class="row" style="margin-top:0">
        <button onclick="send('/arm_up')">Arm Up</button>
        <button onclick="send('/arm_down')">Arm Down</button>
      </div>
      <div class="row">
        <button onclick="send('/claw_open')">Claw Open</button>
        <button onclick="send('/claw_close')">Claw Close</button>
      </div>
      <div class="row">
        <button onclick="send('/sweeper_rest')">Sweeper Rest</button>
        <button onclick="send('/sweeper_push')">Sweeper Push</button>
      </div>
      <div class="row">
        <button onclick="send('/horn')">Horn</button>
      </div>
    </div>
  </div>
</div>

</div>
<div id="msg"></div>

<script>
var camIP = "192.168.4.50";
var autoOn = false;

function showMsg(text) {
  var m = document.getElementById("msg");
  m.textContent = text;
  m.style.display = "block";
  setTimeout(function () { m.style.display = "none"; }, 2000);
}

function send(url) {
  fetch(url).catch(function () { showMsg("Rover not reachable"); });
}

function loadStream() {
  document.getElementById("stream").src = "http://" + camIP + ":81/stream?t=" + Date.now();
}

function streamError() {
  setTimeout(loadStream, 3000);
}

var keepaliveTimer = null;

function startDrive(url) {
  send(url);
  clearInterval(keepaliveTimer);
  keepaliveTimer = setInterval(function () { send("/api/keepalive"); }, 500);
}

function stopDrive() {
  if (keepaliveTimer) {
    clearInterval(keepaliveTimer);
    keepaliveTimer = null;
    send("/release");
  }
}

function stopButton() {
  stopDrive();
  send("/stop");
}

document.addEventListener("visibilitychange", function () {
  if (document.hidden) stopDrive();
});

function toggleAuto() {
  send("/api/auto_pickup?enabled=" + (autoOn ? 0 : 1));
}

function updateStatus() {
  fetch("/api/status")
    .then(function (r) { return r.json(); })
    .then(function (d) {
      var min = Math.floor(d.uptime / 60);
      var sec = d.uptime % 60;
      document.getElementById("uptime").textContent = (min < 10 ? "0" : "") + min + ":" + (sec < 10 ? "0" : "") + sec;
      document.getElementById("clients").textContent = d.wifiStations;
      document.getElementById("camStatus").textContent = d.cameraOnline ? "online" : "offline";
      document.getElementById("motor").textContent = d.motorState;
      document.getElementById("distance").textContent = (d.distanceCm < 0) ? "No object" : d.distanceCm + " cm";

      autoOn = d.autoPickupEnabled;
      var btn = document.getElementById("autoBtn");
      btn.textContent = autoOn ? "Disable Auto-Pickup" : "Enable Auto-Pickup";
      btn.className = autoOn ? "active" : "";

      if (d.cameraIP != camIP) {
        camIP = d.cameraIP;
        loadStream();
      }
    })
    .catch(function () {
      document.getElementById("motor").textContent = "offline";
    });
}

loadStream();
updateStatus();
setInterval(updateStatus, 1000);
</script>
</body>
</html>
)rawliteral";

#endif

