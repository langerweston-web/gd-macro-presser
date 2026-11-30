(function(){let e=document.createElement(`link`).relList;if(e&&e.supports&&e.supports(`modulepreload`))return;for(let e of document.querySelectorAll(`link[rel="modulepreload"]`))n(e);new MutationObserver(e=>{for(let t of e)if(t.type===`childList`)for(let e of t.addedNodes)e.tagName===`LINK`&&e.rel===`modulepreload`&&n(e)}).observe(document,{childList:!0,subtree:!0});function t(e){let t={};return e.integrity&&(t.integrity=e.integrity),e.referrerPolicy&&(t.referrerPolicy=e.referrerPolicy),t.credentials=e.crossOrigin===`use-credentials`?`include`:e.crossOrigin===`anonymous`?`omit`:`same-origin`,t}function n(e){if(e.ep)return;e.ep=!0;let n=t(e);fetch(e.href,n)}})();function e(){return location.protocol===`https:`&&!location.hostname.endsWith(`.local`)}function t(e){return`http://${e.replace(/^https?:\/\//,``).split(`/`)[0]}/`}var n=new class{base=``;setHost(e){let t=e.trim();t?(/^https?:\/\//i.test(t)||(t=`http://${t}`),this.base=t.replace(/\/$/,``)):this.base=``}url(e){if(!this.base)throw Error(`Set device IP / pekopresser.local first`);return`${this.base}${e.startsWith(`/`)?e:`/${e}`}`}async getJson(e){let t=await fetch(this.url(e),{mode:`cors`});if(!t.ok)throw Error(`${e} → ${t.status}`);return t.json()}async post(e,t,n){let r=await fetch(this.url(e),{method:`POST`,body:t,headers:n,mode:`cors`});if(!r.ok)throw Error(`${e} → ${r.status}`);return r}async get(e){let t=await fetch(this.url(e),{mode:`cors`});if(!t.ok)throw Error(`${e} → ${t.status}`);return t}status(){return this.getJson(`/api/status`)}start(){return this.get(`/api/start`)}stop(){return this.get(`/api/stop`)}arm(){return this.get(`/api/arm`)}pause(){return this.get(`/api/pause`)}resume(){return this.get(`/api/resume`)}load(e){return this.get(`/api/load?name=${encodeURIComponent(e)}`)}deleteMacro(e){return this.get(`/api/delete?name=${encodeURIComponent(e)}`)}async uploadPam(e,t){let n=await fetch(this.url(`/api/upload_raw?name=${encodeURIComponent(e)}`),{method:`POST`,headers:{"Content-Type":`application/octet-stream`},body:t.buffer.slice(t.byteOffset,t.byteOffset+t.byteLength),mode:`cors`});if(!n.ok)throw Error(`upload → ${n.status}`)}settings(e){let t=new URLSearchParams;for(let[n,r]of Object.entries(e))t.set(n,String(r));return this.get(`/api/settings?${t}`)}calib(e,t=10,n=`optical`){return this.get(`/api/calib?ch=${e}&n=${t}&mode=${n}`)}wifi(e,t){let n=new URLSearchParams({ssid:e,pass:t});return this.get(`/api/wifi?${n}`)}press(e,t){return this.get(`/api/press?ch=${e}&down=${+!!t}`)}openSocket(e,t){if(!this.base)throw Error(`No host`);let n=new URL(this.base),r=new WebSocket(`ws://${n.hostname}:81/`);return r.onmessage=t=>{try{e(JSON.parse(String(t.data)))}catch{}},r.onerror=e=>t?.(e),r}},r=`70656b6f-0001-4000-8000-00805f9b34fb`,i=`70656b6f-0002-4000-8000-00805f9b34fb`,a=[80,75,83,49];function o(e,t={}){let n=new Uint8Array(28);n.set(a,0),n[4]=e,n[5]=t.flags??0;let r=new DataView(n.buffer);return r.setUint16(6,1,!0),r.setUint32(8,t.attempt??0,!0),r.setUint32(12,t.levelId??0,!0),r.setUint32(16,t.startFrame??0,!0),n[20]=t.startPct??0,n[21]=0,r.setInt16(22,t.latencyMs??0,!0),r.setUint32(24,Date.now()>>>0,!0),n}function s(){return typeof navigator<`u`&&!!navigator.bluetooth}var c=new class{device=null;char=null;get connected(){return!!this.device?.gatt?.connected}async connect(){if(!s())throw Error(`Web Bluetooth needs Chrome/Edge on Android or desktop (not iPhone Safari)`);let e=await navigator.bluetooth.requestDevice({filters:[{namePrefix:`Peko`},{services:[r]}],optionalServices:[r]}),t=await(await e.gatt.connect()).getPrimaryService(r);this.char=await t.getCharacteristic(i),this.device=e}async disconnect(){this.device?.gatt?.disconnect(),this.device=null,this.char=null}async write(e,t){if(!this.char)throw Error(`BLE not connected`);let n=o(e,t),r=n.buffer.slice(n.byteOffset,n.byteOffset+n.byteLength);try{await this.char.writeValueWithoutResponse(r)}catch{await this.char.writeValue(r)}}start(e=0){return this.write(1,{attempt:1,latencyMs:e})}stop(e=!1){return this.write(2,{flags:+!!e})}resume(){return this.write(3)}ping(){return this.write(5)}async fakeStatus(){return{ble:this.connected,playing:!1,paused:!1,macro:`(BLE sync only)`,attempts:0,best:0,presses:[0,0,0],pracStart:0,pracEnd:100,slowMo:1,preset:0,optical:!0,waitingFlash:!1,syncMode:0,wirelessLatencyMs:0,ip:``,files:[]}}};function l(e){let t=0;e.down&&(t|=1),e.player2&&(t|=2);let n=0;return e.button===2?n=1:e.button===3&&(n=2),t|=(n&3)<<2,t}function u(e){let t=new Uint8Array(12+e.events.length*6);t[0]=80,t[1]=65,t[2]=77,t[3]=50,new DataView(t.buffer).setFloat32(4,e.fps,!0),new DataView(t.buffer).setUint32(8,e.events.length,!0);let n=12;for(let r of e.events)new DataView(t.buffer).setUint32(n,r.frame>>>0,!0),t[n+4]=l(r),t[n+5]=r.channel&255,n+=6;return t}function d(e){let t=e.split(/\r?\n/).map(e=>e.trim()).filter(Boolean);if(!t.length)throw Error(`Empty .xd file`);let n=0,r=240;if(!t[0].includes(`|`)){if(r=parseFloat(t[0]),!Number.isFinite(r))throw Error(`Bad FPS in .xd`);n=1}let i=[];for(let e=n;e<t.length;e++){let n=t[e].split(`|`);if(n.length<4)continue;let r=parseInt(n[0],10);if(!Number.isFinite(r))continue;let a=n[1]===`1`,o=parseInt(n[2],10);[1,2,3].includes(o)||(o=1);let s=n[3]!==`1`;i.push({frame:r,down:a,button:o,player2:s,channel:255})}return{fps:r,events:i}}function f(e){let t=JSON.parse(e),n=Number(t.framerate??t.fps??240),r=[],i=t.inputs??t.actions??[];for(let e of i){let t=Number(e.frame??0),n=!!(e.down??e.hold??!1),i=Number(e.btn??e.button??1);[1,2,3].includes(i)||(i=1);let a=!!(e[`2p`]??e.player2??!1),o=Number(e.channel??255);(o<0||o>2)&&(o=255),r.push({frame:t,down:n,button:i,player2:a,channel:o})}return{fps:n,events:r}}function p(e){if(e.length<12)throw Error(`PAM too small`);let t=String.fromCharCode(e[0],e[1],e[2],e[3]),n=new DataView(e.buffer,e.byteOffset,e.byteLength),r=n.getFloat32(4,!0),i=n.getUint32(8,!0),a=t===`PAM2`;if(t!==`PAM1`&&!a)throw Error(`Not a PAM file`);let o=a?6:5,s=[];for(let t=0;t<i;t++){let r=12+t*o;if(r+o>e.length)break;let i=n.getUint32(r,!0),c=e[r+4],l=a?e[r+5]:255,u=!!(c&1),d=!!(c&2),f=c>>2&3,p=f===1?2:f===2?3:1;s.push({frame:i,down:u,button:p,player2:d,channel:l})}return{fps:r,events:s}}async function m(e){let t=e.name.toLowerCase(),n=e.name.replace(/\.[^.]+$/,``).slice(0,20);if(t.endsWith(`.pam`)){let t=p(new Uint8Array(await e.arrayBuffer()));return{name:`${n}.pam`,bytes:u(t),macro:t}}let r=await e.text(),i;if(t.endsWith(`.xd`))i=d(r);else if(t.endsWith(`.json`)||t.endsWith(`.gdr.json`)||t.includes(`.gdr`))i=f(r);else throw Error(`Use .xd, .gdr.json, or .pam`);return{name:`${n}.pam`,bytes:u(i),macro:i}}var h=document.querySelector(`#app`),g=`none`,_=null,v=``,y=null,b=0,x={host:localStorage.getItem(`peko-host`)||`pekopresser.local`,latency:Number(localStorage.getItem(`peko-lat`)||`0`)};function S(e,t=!1){let n=document.querySelector(`.toast`);n||(n=document.createElement(`div`),n.className=`toast`,document.body.appendChild(n)),n.textContent=e,n.classList.toggle(`err`,t),clearTimeout(b),b=window.setTimeout(()=>n?.remove(),3200)}function C(){let e=g!==`none`,t=_?.version?` · FW ${_.version}`:``,n=g===`wifi`?`Wi-Fi connected${t}`:g===`ble`?`Bluetooth connected${t}`:`Not connected`;return`<div class="pill"><span class="dot ${e?`on`:``}"></span>${n}</div>`}function w(){if(!e())return``;let n=t(x.host);return`<div class="banner">
    You’re on the secure website. Wi-Fi control can’t reach your ESP32 from here (browser rule).
    <br><b>Easy fix:</b> open the same app on the device —
    <a href="${n}" target="_blank" rel="noopener">${n}</a>
    — or use <b>Bluetooth</b> below (Chrome/Edge/Android).
  </div>`}function T(){let t=_,n=t?.files??[];h.innerHTML=`
    <header class="hero">
      <div>
        <div class="brand">Peko <span>Presser</span></div>
        <div class="tag">Control your Geometry Dash presser — phone or computer</div>
      </div>
      ${C()}
    </header>

    ${w()}

    <div class="grid two">
      <section class="card">
        <h2>Connect</h2>
        <label>Device address</label>
        <input id="host" type="text" value="${x.host}" placeholder="pekopresser.local or 192.168.x.x" />
        <div class="row" style="margin-top:10px">
          <button id="btn-wifi" class="good" ${e()?`disabled`:``}>Connect Wi-Fi</button>
          <button id="btn-ble" class="secondary" ${s()?``:`disabled`}>Connect Bluetooth</button>
          <button id="btn-disc" class="secondary">Disconnect</button>
        </div>
        <p class="hint">
          Wi-Fi works best when you open this page from the device itself (http://pekopresser.local).
          Bluetooth works from this GitHub website in Chrome, Edge, or Android — not on iPhone Safari.
          On iPhone, use Wi-Fi via the device page.
        </p>
      </section>

      <section class="card">
        <h2>Live status</h2>
        <div class="stats">
          <div class="stat"><b>${t?.attempts??`—`}</b><span>Attempts</span></div>
          <div class="stat"><b>${t?.best??`—`}%</b><span>Best</span></div>
          <div class="stat"><b>${t?.playing?t.paused?`PAUSE`:`PLAY`:`IDLE`}</b><span>State</span></div>
        </div>
        <p class="hint" style="margin-top:10px">
          Macro: <b>${t?.macro||`—`}</b><br>
          IP: <b>${t?.ip||`—`}</b> · Sync: <b>${[`Wi-Fi`,`Light`,`Both`][t?.syncMode??2]??`—`}</b><br>
          Presses: <b>${(t?.presses??[0,0,0]).join(` / `)}</b>
          ${typeof t?.lateCount==`number`?`<br>Late SchedPress: <b>${t.lateCount}</b>`:``}
        </p>
      </section>
    </div>

    <div class="grid two" style="margin-top:12px">
      <section class="card">
        <h2>Playback</h2>
        <div class="row">
          <button id="btn-start" class="good">Start</button>
          <button id="btn-arm" class="warn">Arm</button>
          <button id="btn-stop" class="bad">Stop</button>
        </div>
        <div class="row" style="margin-top:8px">
          <button id="btn-pause" class="secondary">Pause</button>
          <button id="btn-resume" class="secondary">Resume</button>
        </div>
        <label>Wireless latency offset (ms) <b id="latv">${x.latency}</b></label>
        <input id="latency" type="range" min="-100" max="200" value="${x.latency}" />
        <p class="hint">Sent with Bluetooth START, and saved to the device over Wi-Fi.</p>
      </section>

      <section class="card">
        <h2>Macros on SD</h2>
        <label>Upload .xd / .gdr.json / .pam (converts in your browser)</label>
        <input id="file" type="file" accept=".xd,.json,.pam,.gdr.json" />
        <ul class="macro-list" id="macros">
          ${n.length?n.map(e=>`<li class="${e===v?`active`:``}">
              <span class="name">${e}</span>
              <span class="actions">
                <button data-load="${e}" class="secondary">Load</button>
                <button data-del="${e}" class="bad">Delete</button>
              </span>
            </li>`).join(``):`<li><span class="name">No macros yet — upload one</span></li>`}
        </ul>
      </section>
    </div>

    <div class="grid two" style="margin-top:12px">
      <section class="card">
        <h2>Practice & sync</h2>
        <label>Start % <b id="ps">${t?.pracStart??0}</b></label>
        <input id="pracStart" type="range" min="0" max="99" value="${t?.pracStart??0}" />
        <label>End % <b id="pe">${t?.pracEnd??100}</b></label>
        <input id="pracEnd" type="range" min="1" max="100" value="${t?.pracEnd??100}" />
        <label>Slow-mo × <b id="sm">${(t?.slowMo??1).toFixed(2)}</b></label>
        <input id="slow" type="range" min="10" max="200" value="${Math.round((t?.slowMo??1)*100)}" />
        <label>Sync mode</label>
        <select id="syncMode">
          <option value="0" ${(t?.syncMode??2)===0?`selected`:``}>Wireless (UDP/BLE)</option>
          <option value="1" ${(t?.syncMode??2)===1?`selected`:``}>Light sensor only</option>
          <option value="2" ${(t?.syncMode??2)===2?`selected`:``}>Both</option>
        </select>
        <label><input id="opt" type="checkbox" ${t?.optical??!0?`checked`:``}/> Optical flash sensor</label>
        <button id="btn-save" style="margin-top:12px;width:100%">Save settings to device</button>
      </section>

      <section class="card">
        <h2>Timing (frame-perfect aims)</h2>
        <p class="hint">
          Solenoids still jitter a few ms (~±1 frame at 240 FPS). Software aims for µs-accurate fire times;
          calibrate lead times so the <i>physical</i> press lands on the target frame.
        </p>
        <label><input id="precise" type="checkbox" ${t?.preciseSched===!1?``:`checked`}/> Precise FreeRTOS schedule</label>
        <label><input id="kickHold" type="checkbox" ${t?.kickHold===!1?``:`checked`}/> Kick-and-hold PWM</label>
        <label>Kick (ms) <b id="kmv">${t?.kickMs??8}</b></label>
        <input id="kickMs" type="range" min="0" max="40" value="${t?.kickMs??8}" />
        <label>Hold duty (0–255) <b id="hdv">${t?.holdDuty??140}</b></label>
        <input id="holdDuty" type="range" min="40" max="255" value="${t?.holdDuty??140}" />
        <label>Release lead (µs) <b id="rlv">${t?.releaseLeadUs??0}</b></label>
        <input id="releaseLeadUs" type="range" min="0" max="20000" step="100" value="${t?.releaseLeadUs??0}" />
        <label>Fixed timing buffer (ms) <b id="fbv">${t?.fixedBufferMs??10}</b></label>
        <input id="fixedBuffer" type="range" min="0" max="50" step="1" value="${t?.fixedBufferMs??10}" />
        <p class="hint">Default 10 ms — mod sends each live press early; device fires at target−lead. 0 = off. Match the Geode <code>fixed-buffer-ms</code> setting.</p>
        <h3 style="margin-top:14px">Quiet mode (soft landing)</h3>
        <p class="hint">Kick → PWM hold @ 25 kHz → soft duty → ramp on release. Adds latency — recalibrate after enabling. Default OFF.</p>
        <div class="row">
          ${[0,1,2].map(e=>`<label><input id="quiet${e}" type="checkbox" ${t?.quietEn?.[e]??0?`checked`:``}/> Quiet CH${e}</label>`).join(``)}
        </div>
        <label>Quiet kick (ms) <b id="qkv">${t?.quietKickMs??6}</b></label>
        <input id="quietKick" type="range" min="0" max="40" value="${t?.quietKickMs??6}" />
        <label>Quiet hold (%) <b id="qhv">${t?.quietHoldPct??45}</b></label>
        <input id="quietHold" type="range" min="10" max="100" value="${t?.quietHoldPct??45}" />
        <label>Release ramp (ms) <b id="qrv">${t?.quietRampMs??5}</b></label>
        <input id="quietRamp" type="range" min="0" max="40" value="${t?.quietRampMs??5}" />
        <div class="map-grid" style="margin-top:10px">
          ${[0,1,2].map(e=>{let n=t?.leadUs?.[e]??(t?.latency?.[e]??40)*1e3;return`<div>
              <label>CH${e} lead (µs) <b id="luv${e}">${n}</b></label>
              <input id="lead${e}" type="range" min="0" max="120000" step="500" value="${n}" />
            </div>`}).join(``)}
        </div>
        <div class="row" style="margin-top:10px">
          <button id="btn-calib0" class="secondary">Calib CH0</button>
          <button id="btn-calib1" class="secondary">Calib CH1</button>
          <button id="btn-calib2" class="secondary">Calib CH2</button>
        </div>
        <label>Calib mode</label>
        <select id="calibMode">
          <option value="optical">Optical sensor</option>
          <option value="echo">Mod input-echo (UDP)</option>
        </select>
        <p class="hint" style="margin-top:8px">
          ${t?.calib?.ok?`Last calib CH${t.calib.ch}: mean ${(t.calib.meanUs/1e3).toFixed(1)} ms ± ${(t.calib.stdUs/1e3).toFixed(2)} ms (${t.calib.n} samples, ${t.calib.mode})`:t?.calib?.active?`Calibration running…`:`No calib results yet.`}
          ${t?.clockSynced?`<br>Clock synced · RTT ~${((t.clockRttUs??0)/1e3).toFixed(2)} ms`:`<br>Clock not synced yet (mod TimeSync).`}
          ${typeof t?.schedEvents==`number`?`<br>Schedule events loaded: ${t.schedEvents}`:``}
        </p>
      </section>

      <section class="card">
        <h2>Key map (3 channels)</h2>
        <label>Preset</label>
        <select id="preset">
          <option value="0" ${(t?.preset??0)===0?`selected`:``}>Platformer L / R / Jump</option>
          <option value="1" ${(t?.preset??0)===1?`selected`:``}>2-player jumps</option>
        </select>
        <div class="map-grid" style="margin-top:10px">
          ${[0,1,2].map(e=>`<div>
            <label>CH${e} test</label>
            <button data-test="${e}" class="secondary" style="width:100%">Tap</button>
          </div>`).join(``)}
        </div>
        <h2 style="margin-top:16px">Wi-Fi setup</h2>
        <label>Home Wi-Fi name (SSID)</label>
        <input id="ssid" type="text" placeholder="MyWifi" />
        <label>Password</label>
        <input id="wpass" type="password" placeholder="••••••••" />
        <button id="btn-wifi-save" class="secondary" style="margin-top:10px;width:100%">Save Wi-Fi to SD & reboot join</button>
        <p class="hint">Writes /wifi.cfg on the device. Use this from the local device page.</p>
      </section>
    </div>

    <footer>
      Installable app: use browser “Add to Home Screen” / “Install”. ·
      Same site is also served by your ESP32 over Wi-Fi.
    </footer>
  `,D()}function E(e){return document.getElementById(e).value}function D(){document.getElementById(`host`)?.addEventListener(`change`,e=>{x.host=e.target.value.trim(),localStorage.setItem(`peko-host`,x.host)}),document.getElementById(`latency`)?.addEventListener(`input`,e=>{x.latency=Number(e.target.value),localStorage.setItem(`peko-lat`,String(x.latency));let t=document.getElementById(`latv`);t&&(t.textContent=String(x.latency))});let e=(e,t,n)=>{document.getElementById(e)?.addEventListener(`input`,e=>{let r=Number(e.target.value),i=document.getElementById(t);i&&(i.textContent=n(r))})};e(`pracStart`,`ps`,e=>String(e)),e(`pracEnd`,`pe`,e=>String(e)),e(`slow`,`sm`,e=>(e/100).toFixed(2)),e(`kickMs`,`kmv`,e=>String(e)),e(`holdDuty`,`hdv`,e=>String(e)),e(`releaseLeadUs`,`rlv`,e=>String(e)),e(`fixedBuffer`,`fbv`,e=>String(e)),e(`quietKick`,`qkv`,e=>String(e)),e(`quietHold`,`qhv`,e=>String(e)),e(`quietRamp`,`qrv`,e=>String(e));for(let t of[0,1,2])e(`lead${t}`,`luv${t}`,e=>String(e)),document.getElementById(`btn-calib${t}`)?.addEventListener(`click`,()=>L(t));document.getElementById(`btn-wifi`)?.addEventListener(`click`,O),document.getElementById(`btn-ble`)?.addEventListener(`click`,k),document.getElementById(`btn-disc`)?.addEventListener(`click`,A),document.getElementById(`btn-start`)?.addEventListener(`click`,()=>M(`start`)),document.getElementById(`btn-arm`)?.addEventListener(`click`,()=>M(`arm`)),document.getElementById(`btn-stop`)?.addEventListener(`click`,()=>M(`stop`)),document.getElementById(`btn-pause`)?.addEventListener(`click`,()=>M(`pause`)),document.getElementById(`btn-resume`)?.addEventListener(`click`,()=>M(`resume`)),document.getElementById(`btn-save`)?.addEventListener(`click`,I),document.getElementById(`btn-wifi-save`)?.addEventListener(`click`,R),document.getElementById(`file`)?.addEventListener(`change`,N),h.querySelectorAll(`[data-load]`).forEach(e=>e.addEventListener(`click`,()=>P(e.dataset.load))),h.querySelectorAll(`[data-del]`).forEach(e=>e.addEventListener(`click`,()=>F(e.dataset.del))),h.querySelectorAll(`[data-test]`).forEach(e=>e.addEventListener(`click`,()=>z(Number(e.dataset.test))))}async function O(){try{if(e()){S(`Open the device page over http:// for Wi-Fi`,!0);return}n.setHost(x.host),_=await n.status(),g=`wifi`,v=_.macro||``,j(),S(`Wi-Fi connected`),T()}catch(e){S(e instanceof Error?e.message:`Wi-Fi failed`,!0)}}async function k(){try{await c.connect(),g=`ble`,_={...await c.fakeStatus(),attempts:_?.attempts??0},S(`Bluetooth connected`),T()}catch(e){S(e instanceof Error?e.message:`Bluetooth failed`,!0)}}function A(){y?.close(),y=null,c.disconnect(),g=`none`,S(`Disconnected`),T()}function j(){y?.close();try{y=n.openSocket(e=>{_=e;let t=document.querySelector(`.stat:nth-child(3) b`);t&&(t.textContent=e.playing?e.paused?`PAUSE`:`PLAY`:`IDLE`)},()=>{})}catch{}window.setInterval(async()=>{if(g===`wifi`)try{_=await n.status()}catch{}},2500)}async function M(e){try{if(g===`wifi`)e===`start`?await n.start():e===`arm`?await n.arm():e===`stop`?await n.stop():e===`pause`?await n.pause():await n.resume(),_=await n.status();else if(g===`ble`)e===`start`||e===`arm`?await c.start(x.latency):e===`stop`||e===`pause`?await c.stop(e===`stop`):await c.resume();else{S(`Connect first`,!0);return}S(e.toUpperCase()),T()}catch(e){S(e instanceof Error?e.message:`Command failed`,!0)}}async function N(e){let t=e.target,r=t.files?.[0];if(r)try{let{name:e,bytes:t,macro:i}=await m(r);if(g!==`wifi`){let n=new Blob([t.buffer.slice(t.byteOffset,t.byteOffset+t.byteLength)],{type:`application/octet-stream`}),r=document.createElement(`a`);r.href=URL.createObjectURL(n),r.download=e,r.click(),S(`Converted ${i.events.length} events → ${e} (saved to Downloads; connect Wi-Fi to upload)`);return}await n.uploadPam(e,t),_=await n.status(),v=e,S(`Uploaded ${e}`),T()}catch(e){S(e instanceof Error?e.message:`Upload failed`,!0)}finally{t.value=``}}async function P(e){if(g!==`wifi`)return S(`Wi-Fi needed to load macros`,!0);try{await n.load(e),v=e,_=await n.status(),S(`Loaded ${e}`),T()}catch(e){S(e instanceof Error?e.message:`Load failed`,!0)}}async function F(e){if(g!==`wifi`)return S(`Wi-Fi needed`,!0);if(confirm(`Delete ${e}?`))try{await n.deleteMacro(e),_=await n.status(),S(`Deleted`),T()}catch(e){S(e instanceof Error?e.message:`Delete failed`,!0)}}async function I(){if(g!==`wifi`)return S(`Wi-Fi needed to save device settings`,!0);try{await n.settings({start:E(`pracStart`),end:E(`pracEnd`),slow:E(`slow`),preset:E(`preset`),optical:document.getElementById(`opt`).checked?`1`:`0`,syncMode:E(`syncMode`),wlat:x.latency,precise:document.getElementById(`precise`)?.checked?`1`:`0`,kickHold:document.getElementById(`kickHold`)?.checked?`1`:`0`,kickMs:E(`kickMs`),holdDuty:E(`holdDuty`),releaseLeadUs:E(`releaseLeadUs`),fixedBuffer:E(`fixedBuffer`),quiet0:document.getElementById(`quiet0`)?.checked?`1`:`0`,quiet1:document.getElementById(`quiet1`)?.checked?`1`:`0`,quiet2:document.getElementById(`quiet2`)?.checked?`1`:`0`,quietKick:E(`quietKick`),quietHold:E(`quietHold`),quietRamp:E(`quietRamp`),lead0:E(`lead0`),lead1:E(`lead1`),lead2:E(`lead2`)}),_=await n.status(),S(`Settings saved`),T()}catch(e){S(e instanceof Error?e.message:`Save failed`,!0)}}async function L(e){if(g!==`wifi`)return S(`Wi-Fi needed for calib`,!0);try{let t=document.getElementById(`calibMode`)?.value||`optical`;await n.calib(e,10,t),S(`Calib CH${e} started (${t})`);for(let e=0;e<40&&(await new Promise(e=>setTimeout(e,500)),_=await n.status(),!_.calib||_.calib.active);e++);T()}catch(e){S(e instanceof Error?e.message:`Calib failed`,!0)}}async function R(){if(g!==`wifi`)return S(`Connect over Wi-Fi first (use device page)`,!0);try{await n.wifi(E(`ssid`),E(`wpass`)),S(`Wi-Fi saved — device will join that network`)}catch(e){S(e instanceof Error?e.message:`Wi-Fi save failed`,!0)}}async function z(e){if(g!==`wifi`)return S(`Wi-Fi needed for test taps`,!0);try{await n.press(e,!0),setTimeout(()=>void n.press(e,!1),40)}catch(e){S(e instanceof Error?e.message:`Test failed`,!0)}}var B=location.hostname;location.protocol===`http:`&&B!==`localhost`&&B!==`127.0.0.1`&&(B===`pekopresser.local`||B===`192.168.4.1`||/^192\.168\.\d+\.\d+$/.test(B)||/^10\.\d+\.\d+\.\d+$/.test(B))&&(x.host=location.host,n.setHost(x.host),O()),T();