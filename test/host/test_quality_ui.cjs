const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const path = require('node:path');
const project = process.argv[2];
const html = fs.readFileSync(path.join(project, 'include/html_code.h'), 'utf8');
const preview = fs.readFileSync(path.join(project, 'tools/preview.js'), 'utf8');
const config = fs.readFileSync(path.join(project, 'include/GpsConfig.h'), 'utf8');
const firmwareRate = Number(config.match(/GPS_ASSUMED_UPDATE_RATE_HZ\s*=\s*(\d+)/)[1]);
const simulatorRate = Number(preview.match(/ASSUMED_GPS_UPDATE_RATE_HZ\s*=\s*(\d+)/)[1]);
assert.equal(firmwareRate, 10);
assert.equal(simulatorRate, firmwareRate);
const ui = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const storage = new Map([['gps-speedometer-preview-v2', JSON.stringify({history:[32.5], signal:true})]]);
const durableStorage=new Map();
let storageWrites=0, failWrites=false, confirmDelete=true;
let now = Date.UTC(2026,9,19);
function launch(jitter = false) {
    const elements = new Map(), timers = new Map(), domReady = [];
    let nextTimer = 0, sampleTicks = 0;
    function element(tag = 'div') {
        const attrs={};
        let ownText = '';
        return {tag, style:{}, children:[], events:{},setAttribute(k,v){attrs[k]=String(v);},getAttribute(k){return attrs[k]??null;},removeAttribute(k){delete attrs[k];}, hidden:false, className:'', value:'', open:false,
            showModal(){ this.open=true; }, close(){ this.open=false; }, focus(){},
            get textContent() { return ownText + this.children.map(c => typeof c === 'string' ? c : c.textContent).join(''); },
            set textContent(value) { ownText = String(value); this.children = []; },
            classList:{toggle(){},add(){}},
            append(...nodes) { this.children.push(...nodes); }, prepend(node) { this.children.unshift(node); },
            addEventListener(name, fn) { this.events[name] = fn; },
        };
    }
    const get = id => { if (!elements.has(id)) elements.set(id, element()); return elements.get(id); };
    const document = {getElementById:get, createElement:element, createTextNode:text=>({textContent:text}), body:element('body'), addEventListener:(name,fn)=>{if(name === 'DOMContentLoaded') domReady.push(fn);}};
    document.documentElement={lang:'de'};
    document.querySelectorAll=selector=>{
        const key=selector.slice(1,-1), found=new Set();
        function walk(node){ if (!node || typeof node==='string') return; if(node.getAttribute?.(key)!==null && node.getAttribute?.(key)!==undefined) found.add(node); (node.children||[]).forEach(walk); }
        elements.forEach(walk); if(document.body) walk(document.body);
        return [...found];
    };
    const schedule = (fn, delay, interval) => { const id = ++nextTimer; timers.set(id,{fn, at:now+delay, interval}); return id; };
    class Clock extends Date { static now() { return now; } }
    const context = {document, Date:Clock, console, confirm:()=>confirmDelete, location:{protocol:'http:',hostname:'localhost',reload(){}},
        setTimeout:(fn,delay)=>schedule(fn,delay,0),clearTimeout:id=>timers.delete(id),
        setInterval:(fn,delay)=>schedule(fn,delay,delay),clearInterval:id=>timers.delete(id),
        localStorage:{getItem:key=>durableStorage.get(key)??null,setItem:(key,value)=>{ if(failWrites) throw new Error('flash error'); storageWrites++; durableStorage.set(key,value); }},
        sessionStorage:{getItem:key=>storage.get(key)??null,setItem:(key,value)=>storage.set(key,value)},
    };
    for (const tag of html.matchAll(/<[^>]+ id="([^"]+)"[^>]*>/g)) {
        for (const attr of tag[0].matchAll(/(data-i18n(?:-aria|-placeholder)?)="([^"]*)"/g)) get(tag[1]).setAttribute(attr[1],attr[2]);
    }
    const windowEvents = new Map();
    context.addEventListener = (name, fn) => {
        if (!windowEvents.has(name)) windowEvents.set(name, []);
        windowEvents.get(name).push(fn);
    };
    context.dispatchEvent = event => (windowEvents.get(event.type) || []).forEach(fn => fn(event));
    context.Event = class { constructor(type) { this.type = type; } };
    context.scrollTo = () => {};
    context.window = context;
    context.rcDefaultLanguage=durableStorage.get('gps-device-language')||'de';
    vm.createContext(context);
    vm.runInContext(preview, context);
    let latestSocket;
    const sent = [], MockSocket = context.WebSocket;
    context.WebSocket = class extends MockSocket {
        constructor(...args) { super(...args);latestSocket=this; }
        send(message) { sent.push(message); super.send(message); }
    };
    vm.runInContext(ui, context);
    domReady.forEach(fn=>fn());
    return {get, document, sent, receiveRaw:message=>latestSocket.onmessage({data:message}), sendRaw:message=>latestSocket.send(message), advance(ms) {
        const until = now+ms;
        while (true) {
            const due = [...timers.entries()].filter(([,t])=>t.at<=until).sort((a,b)=>a[1].at-b[1].at)[0];
            if (!due) break;
            const [id,timer] = due; now=timer.at; timers.delete(id);
            if (timer.interval) timers.set(id,{...timer,at:now+timer.interval+(jitter && timer.interval===100 ? (++sampleTicks%2 ? -1 : 1) : 0)});
            timer.fn();
        }
        now=until;
    }};
}
const state = () => JSON.parse(storage.get('gps-speedometer-preview-v2'));
let app = launch();
app.advance(2500);
assert.match(app.get('velocityListUl').textContent, /GPS-Integrität —\/100/);
assert.equal(app.get('maxValue').textContent, Number(state().maximum).toLocaleString('de-DE', {minimumFractionDigits:1,maximumFractionDigits:1}));
assert.equal(app.get('btn1').disabled,false);
app.get('btn1').events.click();
assert.equal(app.sent.at(-1),'VelocityCaptureAndReset');
assert.equal(app.get('btn1').disabled,true);
const commandsBeforeDoubleClick = app.sent.length;
app.get('btn1').events.click();
assert.equal(app.sent.length,commandsBeforeDoubleClick);
app.advance(125);
const savedPeak = state().history.at(-1);
assert(savedPeak.quality.score > 65);
assert.equal(state().hasMaximum,false); // Same action saved and reset the peak.
assert.equal(state().maximum,0);
assert.equal(state().maxQuality,null);
assert.equal(app.get('btn1').disabled,true);
assert.equal(app.get('maxValue').textContent,'—'); // Saved reply must not overwrite the new run.
assert.equal(app.get('actionLabel').textContent,'Speichern & neu starten');
assert.equal(app.get('confirmStatus').textContent,'');
assert.match(app.get('velocityListUl').textContent, /GPS-Integrität \d+\/100/);
assert.match(app.get('velocityListUl').textContent, /HDOP/);
app.advance(250); // The next run captures fresh samples automatically.
assert(state().hasMaximum);
assert.equal(app.get('btn1').disabled,false);
assert.equal(app.get('maxValue').textContent, Number(state().maximum).toLocaleString('de-DE', {minimumFractionDigits:1,maximumFractionDigits:1}));
const nextPeak = {speed:state().maximum, quality:state().maxQuality};
const signal = app.document.body.children[0].children[1];
signal.events.click(); app.advance(200);
assert.equal(app.get('currentVelocity').textContent,'—');
assert.deepEqual(state().history.at(-1), savedPeak);
app = launch(); app.advance(150);
assert.match(app.get('velocityListUl').textContent, new RegExp('GPS-Integrität '+savedPeak.quality.score+'/100'));
app.get('btn1').events.click(); app.advance(150);
assert.deepEqual({speed:state().history.at(-1).speed,quality:state().history.at(-1).quality},nextPeak); // Also saves offline, then resets.
assert.equal(state().hasMaximum,false);
const lengthBefore=state().history.length;
const commandCountBeforeEmptyClick = app.sent.length;
app.get('btn1').events.click(); app.advance(150);
assert.equal(state().history.length,lengthBefore);
assert.equal(app.sent.length,commandCountBeforeEmptyClick);
assert.equal(app.get('btn1').disabled,true);
assert.equal(app.get('maxValue').textContent,'—');
assert.equal(app.get('confirmStatus').textContent,'');
const marginal = app.document.body.children[0].children[3];
marginal.events.click(); app.advance(2400);
app.get('btn1').events.click(); app.advance(125);
assert(state().history.at(-1).quality.score < 65);
assert.equal(state().hasMaximum,false);
assert.equal(app.sent.includes('VelocityReset'),false);
assert.equal(app.sent.includes('VelocityRequest'),false);
console.log('PASS: live run maximum, atomic save/restart, double-click guard, fresh next run, saved quality, offline capture, reload and empty run.');

// The preview's Wi-Fi fault affects sockets, not GPS-Integrität data or ESP measurements.
const historyLengthBeforeWifi = state().history.length;
const capturesBeforeWifi = app.sent.filter(message => message === 'VelocityCaptureAndReset').length;
const readsBeforeWifi = app.sent.filter(message => message === 'VelocityListRequest').length;
const wifi = app.document.body.children[0].children[4];
for (let cycle = 0; cycle < 3; cycle++) {
    wifi.events.click();
    assert.equal(app.get('btn1').disabled,true);
    assert.equal(app.get('maxValue').textContent,'—');
    app.advance(15000); // Includes repeatedly hanging CONNECTING attempts.
    assert(state().hasMaximum); // Simulated ESP kept measuring outside Wi-Fi range.
    assert.equal(state().history.length,historyLengthBeforeWifi);
    wifi.events.click();
    app.advance(200);
    assert.equal(app.get('connectionText').textContent,'Verbunden');
    assert.equal(app.get('velocityListUl').children.length,historyLengthBeforeWifi);
    assert.equal(app.get('btn1').disabled,false);
}
assert.equal(app.sent.filter(message => message === 'VelocityCaptureAndReset').length,capturesBeforeWifi);
assert.equal(app.sent.filter(message => message === 'VelocityListRequest').length,readsBeforeWifi+3);
console.log('PASS: repeated 15-second Wi-Fi outages, stalled handshakes, automatic recovery, no duplicate history or repeated saves.');

// Only selected measurements reach flash; naming preserves original GPS-Integrität quality.
assert.equal(storageWrites,0);
const namedPeak=state().history.at(-1);
const originalQuality=JSON.stringify(namedPeak.quality);
app.get('velocityListUl').children[0].children.at(-2).events.click();
assert.equal(app.get('recordDialog').open,true);
app.get('recordName').value='High-Speed-Rekord';
app.get('recordVehicle').value='RC & <Auto> 🏎';
app.get('recordDate').value='2026-10-19';
app.get('recordForm').events.submit({preventDefault(){}});
assert.equal(app.get('recordSubmit').disabled,true);
app.advance(125);
assert.equal(app.get('recordDialog').open,false);
assert.match(app.get('recordList').textContent,/High-Speed-Rekord/);
assert.match(app.get('velocityListUl').children[0].textContent,/High-Speed-Rekord/);
assert.equal(storageWrites,1);
const stored=JSON.parse(durableStorage.get('gps-speedometer-records-v1'));
assert.equal(stored.items.length,1);
assert.equal(stored.items[0].speed,namedPeak.speed);
assert.equal(JSON.stringify(stored.items[0].quality),originalQuality);
// Re-saving unchanged metadata causes no additional flash write or duplicate.
app.get('velocityListUl').children[0].children.at(-2).events.click();
app.get('recordForm').events.submit({preventDefault(){}});app.advance(125);
assert.equal(storageWrites,1);
assert.equal(app.get('recordList').children.length,1);
// Failed commit cannot display a successful rename or lose the old value.
app.get('recordList').children[0].children.at(-1).events.click();
app.get('recordName').value='Must not be saved';
failWrites=true;
app.get('recordForm').events.submit({preventDefault(){}});app.advance(125);
assert.equal(app.get('recordDialog').open,true);
assert.match(app.get('recordError').textContent,/fehlgeschlagen/);
assert.match(app.get('recordList').textContent,/High-Speed-Rekord/);
assert.equal(storageWrites,1);
failWrites=false;
app.get('recordCancel').events.click();
console.log('PASS: explicit named record save, preserved GPS-Integrität snapshot, idempotent re-save and failed flash rollback.');

// Restart the ESP model, keeping the browser and GPS-Integrität environment alive.
const reboot = app.document.body.children[0].children[5];
const oldStarted = state().started;
const rebootAt = now;
const savesBeforeReboot = app.sent.filter(message => message === 'VelocityCaptureAndReset').length;
assert(state().history.length > 0);
reboot.events.click();
assert.equal(reboot.disabled,true);
assert.equal(state().started,rebootAt);
assert(state().started > oldStarted);
assert.deepEqual(state().history,[]);
assert.equal(state().hasMaximum,false);
assert.equal(state().maxQuality,null);
assert.equal(state().maximum,0);
assert.equal(app.get('btn1').disabled,true);
app.advance(1000);
assert.equal(state().hasMaximum,false); // No sampling while the ESP is booting.
assert.equal(reboot.disabled,true);
app.advance(2500);
assert.equal(reboot.disabled,false);
assert.equal(app.get('connectionText').textContent,'Verbunden');
assert.equal(app.get('velocityListUl').children.length,0);
assert.equal(app.get('measurementCount').textContent,'0 Einträge');
assert.match(app.get('recordList').textContent,/High-Speed-Rekord/);
assert.equal(storageWrites,1);
assert.equal(app.get('time').textContent,'00:03');
assert(state().hasMaximum); // New samples, not the previous peak.
assert.equal(state().history.length,0);
assert.equal(app.sent.filter(message => message === 'VelocityCaptureAndReset').length,savesBeforeReboot);
// The simulated WLAN range setting must remain independent of the reboot.
wifi.events.click();
reboot.events.click();
app.advance(3000);
assert.notEqual(app.get('connectionText').textContent,'Verbunden');
assert.equal(state().history.length,0);
wifi.events.click();app.advance(200);
assert.equal(app.get('connectionText').textContent,'Verbunden');
assert.equal(app.get('velocityListUl').children.length,0);
console.log('PASS: ESP reboot resets uptime/peaks/history/quality, pauses sampling, reconnects automatically and preserves simulated WLAN range loss.');

// A new browser session loads the independent simulated flash, then edits/deletes.
app=launch(); app.advance(200);
assert.match(app.get('recordList').textContent,/High-Speed-Rekord/);
assert.equal(app.get('velocityListUl').children.length,0);
assert.equal(storageWrites,1);
app.get('recordList').children[0].children.at(-1).events.click();
app.get('recordName').value='Rekord umbenannt';
app.get('recordForm').events.submit({preventDefault(){}});app.advance(125);
assert.match(app.get('recordList').textContent,/Rekord umbenannt/);
assert.equal(storageWrites,2);
app.get('recordList').children[0].children.at(-1).events.click();
app.get('recordDelete').events.click();
assert.equal(storageWrites,2); // Explicit second click required.
app.get('recordDelete').events.click();app.advance(125);
assert.equal(app.get('recordList').children.length,0);
assert.equal(storageWrites,3);
console.log('PASS: durable records survive ESP and browser restart; edit and confirmed delete persist.');

// Language changes never send device commands or alter measurement metadata.
app.get('btn1').events.click();app.advance(125);
const measurementBeforeLanguage=JSON.stringify(state());
const sendsBeforeLanguage=app.sent.length;
app.get('languageToggle').events.click();
assert.equal(app.document.documentElement.lang,'en');
assert.equal(app.get('historyTitle').textContent,'Your measurements');
assert.equal(app.get('connectionText').textContent,'Connected');
assert.equal(app.get('actionLabel').textContent,'Save & start new run');
assert.match(app.get('velocityListUl').textContent,/Measurement/);
assert.doesNotMatch(app.get('velocityListUl').textContent,/Data age/);
assert.match(app.get('velocityListUl').textContent,/Save as record/);
assert.equal(app.sent.length,sendsBeforeLanguage);
assert.equal(JSON.stringify(state()),measurementBeforeLanguage);
app.get('velocityListUl').children[0].children.at(-2).events.click();
assert.equal(app.get('recordEditorTitle').textContent,'Save record');
app.get('recordName').value='Deutscher Name bleibt';
app.get('recordVehicle').value='Mein Auto';
app.get('languageToggle').events.click(); // Programmatic test of an open editor.
assert.equal(app.get('recordEditorTitle').textContent,'Rekord sichern');
assert.equal(app.get('recordName').value,'Deutscher Name bleibt');
assert.equal(app.get('recordVehicle').value,'Mein Auto');
app.get('recordCancel').events.click();
app.get('languageToggle').events.click();
app.get('deviceLanguage').value='en';app.get('deviceLanguageSave').events.click();app.advance(125);
app=launch();app.advance(200);
assert.equal(app.document.documentElement.lang,'en');
assert.equal(app.get('connectionText').textContent,'Connected');
assert.equal(app.get('historyTitle').textContent,'Your measurements');
assert.match(app.document.body.children[0].textContent,/Restart ESP/);
app.get('languageToggle').events.click();
assert.equal(app.document.documentElement.lang,'de');
assert.equal(app.get('historyTitle').textContent,'Deine Messungen');
console.log('PASS: live DE/EN switch, dynamic labels/quality, editor drafts, no device commands or measurement changes, remembered language and translated simulator.');

app.get('deviceLanguage').value='de';app.get('deviceLanguageSave').events.click();app.advance(125);
const commandsBeforeDiagnostics=app.sent.length;
app.get('diagnosticsOpen').events.click();
assert.equal(app.get('speedometerView').hidden,true);
assert.equal(app.get('diagnosticsView').hidden,false);
app.advance(11000);
assert.equal(app.get('diagRmc').textContent,'10,0 Hz');
assert.equal(app.get('diagGga').textContent,'10,0 Hz');
assert.equal(app.get('diagnosticsMode').textContent,'Simulation');
assert.equal(app.sent.length,commandsBeforeDiagnostics);
app.get('languageToggle').events.click();
assert.equal(app.get('diagRmc').textContent,'10.0 Hz');
app.get('diagnosticsBack').events.click();
assert.equal(app.get('speedometerView').hidden,false);
assert.equal(app.get('diagnosticsView').hidden,true);
assert.equal(app.sent.length,commandsBeforeDiagnostics);
console.log('PASS: diagnostic subview, measured simulated rate window, language formatting, navigation without reconnect/reset/device commands.');

// Real browser timers alternate slightly below/above their nominal delay.
// A 99 ms tick must not be dropped; socket reads must not create extra samples.
app=launch(true);app.advance(12000);
const jitterRate=Number(app.get('diagRmc').textContent.replace(',','.').split(' ')[0]);
assert(Math.abs(jitterRate-10)<=0.11, 'Timer jitter reduced the simulated rate to '+jitterRate+' Hz');
assert.equal(app.get('diagRmc').textContent,app.get('diagGga').textContent);
console.log('PASS: 99/101 ms browser timer jitter preserves the nominal 10 Hz simulated GPS rate.');

storage.set('gps-speedometer-preview-v2',JSON.stringify({...state(),signal:true,poor:false,marginal:false,accuracyPoor:false,provideAccuracy:true}));
durableStorage.set('rc-speed-language','de');
app=launch();app.advance(12000);
assert.equal(app.get('diagBasis').textContent,'sAcc');
assert.equal(app.get('diagAccuracy').textContent,'0,36 km/h');
const accuracyToggle=app.document.body.children[0].children[6];
accuracyToggle.events.click();app.advance(11000);
assert.notEqual(app.get('currentVelocity').textContent,'—');
assert.equal(app.get('diagQualified').textContent,'0,0 Hz');
assert.equal(app.get('diagnosticsReason').textContent,'sAcc über Grenzwert');
assert.equal(app.get('diagAccuracy').textContent,'2,88 km/h');
console.log('PASS: sAcc shown in km/h; high uncertainty preserves live speed while blocking new qualified peaks.');

// Preserve an 80 km/h unfiltered peak next to a qualified 75 km/h run.
const checkedQ={score:80,sats:10,hdop:0,age:0,stable:2000,speedAccuracy:0.1};
const rawQ={speed:80,score:27,sats:10,hdop:0,age:0,stable:0,speedAccuracy:0.6};
storage.set('gps-speedometer-preview-v2',JSON.stringify({started:now,bootTag:'1234567812345678',history:[],signal:false,maximum:75,maxQuality:checkedQ,hasMaximum:true,observed:rawQ}));
durableStorage.set('rc-speed-language','de');
app=launch();app.advance(200);
assert.equal(app.get('maxValue').textContent,'75,0');
assert.match(app.get('observedMaximum').textContent,/80,0/);
assert.equal(app.get('observedMaximum').hidden,false);
app.receiveRaw('runObserved_'+JSON.stringify({...rawQ,speed:75.04}));
assert.equal(app.get('observedMaximum').hidden,true);
assert.equal(app.get('peakGrid').style.gridTemplateColumns,'minmax(0,1fr)');
app.receiveRaw('runObserved_'+JSON.stringify({...rawQ,speed:75.06}));
assert.equal(app.get('observedMaximum').hidden,false);
app.receiveRaw('runMax_75.06|80|10|0|0|2000||0.1');
assert.equal(app.get('observedMaximum').hidden,true);
app.receiveRaw('runMax_75|80|10|0|0|2000||0.1');
app.receiveRaw('runObserved_'+JSON.stringify(rawQ));

assert.doesNotMatch(app.get('maxQuality').textContent,/Punkte|\/ 25/); // Keep the expanded details concise.
app.get('btn1').events.click();app.advance(125);
assert.equal(state().history[0].speed,75);
assert.equal(state().history[0].observed.speed,80);
assert.match(app.get('velocityListUl').textContent,/80,0/);
assert.equal(state().observed,null);
// A raw-only run stays in temporary history and never gains a record button.
storage.set('gps-speedometer-preview-v2',JSON.stringify({started:now,bootTag:'1234567812345678',history:[],signal:false,maximum:0,maxQuality:null,hasMaximum:false,observed:rawQ}));
app=launch();app.advance(200);
assert.equal(app.get('btn1').disabled,false);
assert.equal(app.get('actionLabel').textContent,'Run beenden & neu starten');
app.get('btn1').events.click();app.advance(125);
assert.equal(state().history[0].qualified,false);
assert.match(app.get('velocityListUl').textContent,/Ungeprüfter Run/);
assert.doesNotMatch(app.get('velocityListUl').textContent,/Als Rekord sichern/);
app=launch();app.advance(200);
assert.match(app.get('velocityListUl').textContent,/Ungeprüfter Run/);
assert.match(app.get('velocityListUl').textContent,/80,0/);
console.log('PASS: observed/qualified run snapshots, concise quality details, raw-only capture, reload retention and no record action for unqualified history.');

const beforeForgedSave=durableStorage.get('gps-speedometer-records-v1');
app.sendRaw(['RecordSave','forged',state().history[0].source,'Ungeprüfter Rekord','','2026-10-20'].map(encodeURIComponent).join('|'));
app.advance(125);
assert.equal(durableStorage.get('gps-speedometer-records-v1'),beforeForgedSave);
console.log('PASS: even a direct forged record-save command cannot promote an unqualified-only run.');

// OTA is opt-in, validates the password, expires, and can be disabled early.
app=launch();app.advance(200);
assert.equal(app.get('otaPassword').disabled,false);
app.get('otaPassword').value='short';app.get('otaToggle').events.click();
assert.match(app.get('otaStatus').textContent,/8–64/);
app.get('otaPassword').value='Test-OTA-2026';app.get('otaToggle').events.click();
assert.equal(app.get('otaPassword').disabled,true);
assert.match(app.get('otaStatus').textContent,/300 s/);
app.advance(300100);
assert.equal(app.get('otaPassword').disabled,false);
app.get('otaPassword').value='Test-OTA-2026';app.get('otaToggle').events.click();
app.get('otaToggle').events.click();
assert.equal(app.get('otaPassword').disabled,false);
assert.equal(app.get('otaProgressWrap').hidden,true);
app.receiveRaw('ota_'+JSON.stringify({active:true,busy:true,seconds:100,error:''}));
assert.equal(app.get('btn1').disabled,true);assert.equal(app.get('otaToggle').disabled,true);
assert.equal(app.get('otaProgressWrap').hidden,false);
assert.equal(app.get('otaProgressFill').style.width,'40%');
assert.equal(app.get('otaProgressText').textContent,'');
app.receiveRaw('ota_'+JSON.stringify({active:true,busy:true,progress:42,seconds:98,error:''}));
assert.equal(app.get('otaProgressWrap').hidden,false);
assert.equal(app.get('otaProgressFill').style.width,'42%');
assert.equal(app.get('otaProgressText').textContent,'42 %');
assert.equal(app.get('otaProgressBar').getAttribute('aria-valuenow'),'42');
assert.equal(app.get('otaStatus').textContent,'Update läuft …');
app.receiveRaw('ota_'+JSON.stringify({active:true,busy:true,progress:100,seconds:95,error:''}));
assert.equal(app.get('otaProgressWrap').hidden,false);
assert.equal(app.get('otaProgressText').textContent,'100 %');
assert.match(app.get('otaStatus').textContent,/startet neu/);
app.receiveRaw('ota_'+JSON.stringify({active:false,busy:false,progress:100,seconds:0,error:''}));
assert.equal(app.get('otaProgressWrap').hidden,true);
assert.match(app.get('otaStatus').textContent,/startet neu/);
app.receiveRaw('ota_'+JSON.stringify({active:false,busy:false,progress:0,seconds:0,error:''}));
assert.equal(app.get('otaStatus').textContent,'OTA aus');
console.log('PASS: OTA password validation, clearing, activation, expiry, manual shutdown, progress bar and update lock.');

// Unknown EEPROM contents stay blocked until explicit recovery; failed writes stay blocked.
durableStorage.set('gps-speedometer-records-v1','invalid old EEPROM');
app=launch();app.advance(200);
assert.equal(app.get('recordInitialize').hidden,false);
assert.match(app.get('recordStorageStatus').textContent,/nicht verf/);
failWrites=true;
app.sendRaw('RecordInitialize|init-fail|ERASE');app.advance(125);
assert.equal(durableStorage.get('gps-speedometer-records-v1'),'invalid old EEPROM');
assert.equal(app.get('recordInitialize').hidden,false);
failWrites=false;
app.sendRaw('RecordInitialize|init-ok|ERASE');app.advance(125);
assert.equal(app.get('recordInitialize').hidden,true);
assert.deepEqual(JSON.parse(durableStorage.get('gps-speedometer-records-v1')),{nextId:1,items:[]});
app=launch();app.advance(200);
assert.equal(app.get('recordInitialize').hidden,true);
console.log('PASS: corrupt storage stays blocked, explicit initialization, failed-write preservation and recovery after reconnect.');

// Deleting temporary history keeps durable records and never reuses source IDs.
storage.delete("gps-speedometer-preview-v2");
app=launch();app.advance(500);
app.get('btn1').events.click();app.advance(125);
const deletedSource=state().history.at(-1).source;
const durableBeforeDelete=durableStorage.get('gps-speedometer-records-v1');
const deleteButton=app.get('velocityListUl').children[0].children.at(-1);
assert.equal(deleteButton.getAttribute('aria-label'),'Aus Verlauf löschen');
assert.match(deleteButton.innerHTML,/<svg/);
deleteButton.events.click();
assert.equal(app.get('confirmDialog').open,true);
app.get('confirmCancel').events.click();app.advance(300);
assert.equal(app.get('confirmDialog').open,false);
assert(state().history.some(peak=>peak.source===deletedSource));
assert(!app.sent.includes('HistoryDelete|'+deletedSource));
app.get('velocityListUl').children[0].children.at(-1).events.click();
app.get('confirmAccept').events.click();app.advance(300);
assert(!state().history.some(peak=>peak.source===deletedSource));
assert.equal(app.get('velocityListUl').children.length,state().history.length);
assert.equal(durableStorage.get('gps-speedometer-records-v1'),durableBeforeDelete);
app.advance(500);app.get('btn1').events.click();app.advance(125);
assert.notEqual(state().history.at(-1).source,deletedSource);
app=launch();app.advance(200);
assert(!state().history.some(peak=>peak.source===deletedSource));
assert.equal(app.get('velocityListUl').children.length,state().history.length);
console.log('PASS: temporary deletion persists on reconnect, preserves records and keeps source IDs unique.');

app.receiveRaw('diag_'+JSON.stringify({rates:[10,10,10,10,10],basis:'sAcc',dataAge:83}));
assert.equal(app.get('diagDataAge').textContent,'83 ms');
assert.equal(app.get('diagDataAgeRow').hidden,false);
app.receiveRaw('diag_'+JSON.stringify({rates:[0,0,0,0,0],basis:'sAcc',dataAge:9083}));
assert.equal(app.get('diagDataAge').textContent,'9083 ms');
app.receiveRaw('diag_'+JSON.stringify({rates:[0,0,0,0],dataAge:-1}));
assert.equal(app.get('diagDataAgeRow').hidden,true);
console.log('PASS: measured live packet age, increasing during outage, hidden before first reception.');

// Browser switch is local; persistent device default is explicit and survives reload.
app.get('deviceLanguage').value='en';app.get('deviceLanguageSave').events.click();app.advance(125);
app=launch();app.advance(200);assert.equal(app.document.documentElement.lang,'en');
app.get('languageToggle').events.click();assert.equal(app.document.documentElement.lang,'de');
app=launch();app.advance(200);assert.equal(app.document.documentElement.lang,'en');
failWrites=true;
app.get('deviceLanguage').value='de';app.get('deviceLanguageSave').events.click();app.advance(125);
assert.equal(durableStorage.get('gps-device-language'),'en');
assert.equal(app.get('deviceLanguageStatus').textContent,'Could not save');
failWrites=false;
app.get('deviceLanguage').value='de';app.get('deviceLanguageSave').events.click();app.advance(125);
app=launch();app.advance(200);assert.equal(app.document.documentElement.lang,'de');
console.log('PASS: explicit per-device default, reload persistence, temporary browser switch and failed-save preservation.');

// Battery telemetry, malformed packets, localization and disconnect.
const batteryPacket={valid:true,voltage:3.85,percent:50,raw:804,filteredRaw:803.8};
app.receiveRaw('battery_'+JSON.stringify(batteryPacket));
assert.equal(app.get('batteryPercent').textContent,'50 %');
assert.equal(app.get('batteryFill').getAttribute('width'),'9');
assert.equal(app.get('batteryVoltage').textContent,'3,850 V');
app.receiveRaw('battery_'+JSON.stringify({...batteryPacket,percent:150}));
assert.equal(app.get('batteryPercent').textContent,'50 %');
app.receiveRaw('battery_'+JSON.stringify({...batteryPacket,percent:9}));
assert.match(app.get('batteryIndicator').className,/critical/);
app.get('languageToggle').events.click();
assert.equal(app.get('batteryVoltage').textContent,'3.850 V');
assert.equal(app.get('batteryIndicator').getAttribute('aria-label'),'Battery: 9 %');
app.receiveRaw('battery_'+JSON.stringify({...batteryPacket,valid:false,raw:0,filteredRaw:0,voltage:0}));
assert.equal(app.get('batteryPercent').textContent,'— %');
app.receiveRaw('battery_'+JSON.stringify(batteryPacket));
app.document.body.children[0].children[4].events.click();
assert.equal(app.get('batteryPercent').textContent,'— %');
assert.equal(app.get('batteryVoltage').textContent,'—');
console.log('PASS: battery fill, thresholds, invalid telemetry, localization and stale-value clearing.');

// Speed profile graph, automatic acceleration analysis, measured & estimated 0-80 / 80-0 markers, run traces and i18n.
storage.delete('gps-speedometer-preview-v2');
app=launch();
assert.equal(app.get('telemetryEmpty').hidden,false);
app.advance(9000);
assert.equal(app.get('telemetryEmpty').hidden,true);
assert.match(app.get('accelMaxValue').textContent,/^\+\d+,\d m\/s²$/);
assert.match(app.get('decelMaxValue').textContent,/^−\d+,\d m\/s²$/);
assert.match(app.get('sprintValue').textContent,/^\d+,\d{2} s$/);
assert.match(app.get('sprintMeta').textContent,/Gemessen/);
assert.match(app.get('brakeValue').textContent,/^\d+,\d{2} s$/);
assert.match(app.get('brakeMeta').textContent,/Gemessen/);
assert.match(app.get('telemetrySvg').innerHTML,/<path /);
assert.match(app.get('telemetrySvg').innerHTML,/<polygon /);
assert.match(app.get('telemetrySvg').innerHTML,/0–80: \d+,\d{2} s/);
assert.match(app.get('telemetrySvg').innerHTML,/80–0: \d+,\d{2} s/);
assert.match(app.get('telemetrySvg').innerHTML,/>−[\d,]+ s</);
assert.match(app.get('telemetrySvg').innerHTML,/>Jetzt</);
assert.match(app.get('zeroToPeakLabel').textContent,/0 → Max \(\d+,\d km\/h\)/);
assert.match(app.get('zeroToPeakValue').textContent,/^\d+,\d{2} s$/);
assert.match(app.get('zeroToPeakMeta').textContent,/Gemessen/);
// Clicking the chart opens the dedicated Graph Tab with zoom, section focus, minimap & inspector.
app.get('telemetryChart').events.click();
assert.equal(app.get('speedometerView').hidden,true);
assert.equal(app.get('graphView').hidden,false);
assert.equal(app.get('graphMinimapWrap').hidden,true);
assert.equal(app.get('zoomResetBtn').textContent,'1×');
assert.match(app.get('inspectSpeed').textContent,/\d+,\d km\/h/);
assert.match(app.get('inspectTime').textContent,/\d+,\d{2} s/);
app.get('zoomInBtn').events.click();
assert.equal(app.get('graphMinimapWrap').hidden,false);
assert.notEqual(app.get('zoomResetBtn').textContent,'1×');
// Pausing freezes the live graph even as new GPS samples arrive; resuming catches up.
app.get('graphPauseBtn').events.click();
assert.match(app.get('graphViewMeta').textContent,/Pausiert/);
assert.match(app.get('telemetryMeta').textContent,/Pausiert/);
const frozenSvg=app.get('graphDetailSvg').innerHTML;
app.advance(2000);
assert.equal(app.get('graphDetailSvg').innerHTML,frozenSvg);
app.get('zoomResetBtn').events.click();
assert.equal(app.get('graphMinimapWrap').hidden,true);
assert.equal(app.get('zoomResetBtn').textContent,'1×');
app.get('graphBack').events.click();
assert.equal(app.get('speedometerView').hidden,false);
assert.equal(app.get('graphView').hidden,true);
app.get('telemetryPauseBtn').events.click();
assert.doesNotMatch(app.get('telemetryMeta').textContent,/Pausiert/);
// Switching target to 100 km/h evaluates estimated 0-100 / 100-0 from the 0-93.5 km/h run.
app.get('targetBtn100').events.click();
assert.equal(app.get('sprintLabel').textContent,'0–100 km/h');
assert.equal(app.get('brakeLabel').textContent,'100–0 km/h');
assert.match(app.get('sprintValue').textContent,/^~\d+,\d{2} s$/);
assert.match(app.get('sprintMeta').textContent,/Geschätzt/);
assert.match(app.get('brakeValue').textContent,/^~\d+,\d{2} s$/);
assert.match(app.get('brakeMeta').textContent,/Geschätzt/);
assert.match(app.get('telemetrySvg').innerHTML,/0–100: ~\d+,\d{2} s/);
app.get('targetBtn80').events.click();
// Saving the run archives its trace and lets the user inspect #01 alongside Live, with DE/EN formatting.
app.get('btn1').events.click();app.advance(125);
assert.equal(app.get('telemetryRunBar').hidden,false);
assert.equal(app.get('telemetryRunBar').children.length,2);
app.get('telemetryRunBar').children[1].events.click();
assert.match(app.get('telemetryMeta').textContent,/#01/);
assert.match(app.get('telemetrySvg').innerHTML,/>0 s</);
assert.match(app.get('sprintMeta').textContent,/Gemessen/);
app.get('languageToggle').events.click();
assert.equal(app.get('telemetryTitle').textContent,'Speed profile');
assert.match(app.get('sprintMeta').textContent,/Measured/);
assert.match(app.get('sprintValue').textContent,/^\d+\.\d{2} s$/);
app.get('languageToggle').events.click();
// Synthetic partial run (0 -> 50 -> 0 km/h in 1s + 1s) verifies 80 km/h estimation math (~1.60 s).
app.document.body.children[0].children[1].events.click(); // Pause simulator GPS
app.document.body.children[0].children[5].events.click(); // Reboot to clear traces
app.advance(3000);
assert.equal(app.get('telemetryRunBar').hidden,true);
[0,12.5,25,37.5,50,37.5,25,12.5,0].forEach(v=>{
    app.receiveRaw('fix_Ja');
    app.receiveRaw('curVelocity_'+v.toFixed(2));
    app.advance(250);
});
assert.match(app.get('accelMaxValue').textContent,/^\+13,9 m\/s²$/);
assert.match(app.get('decelMaxValue').textContent,/^−13,9 m\/s²$/);
assert.match(app.get('sprintValue').textContent,/^~1,60 s$/);
assert.match(app.get('sprintMeta').textContent,/Geschätzt/);
assert.match(app.get('brakeValue').textContent,/^~1,60 s$/);
assert.match(app.get('brakeMeta').textContent,/Geschätzt/);
assert.match(app.get('telemetrySvg').innerHTML,/0–80: ~1,60 s/);
assert.match(app.get('telemetrySvg').innerHTML,/80–0: ~1,60 s/);
// GPS standstill noise (~0.5..1.4 km/h) before launch is treated as stationary ~0 for 0 -> Max and 0 -> 80.
app.document.body.children[0].children[5].events.click(); // Reboot to start clean trace
app.advance(3000);
[0.5,1.4,0.8,1.1,20,45,70,90].forEach(v=>{
    app.receiveRaw('fix_Ja');
    app.receiveRaw('curVelocity_'+v.toFixed(2));
    app.advance(250);
});
assert.equal(app.get('zeroToPeakValue').textContent,'1,00 s');
assert.match(app.get('zeroToPeakMeta').textContent,/Gemessen/);
assert.match(app.get('zeroToPeakMeta').textContent,/Start ~1,1 km\/h/);
assert.equal(app.get('sprintValue').textContent,'0,88 s');
console.log('PASS: speed profile graph, max accel/decel, 0->Max with standstill tolerance, graph zoom tab, measured & estimated 0-80 / 80-0 markers, archived run switching and i18n.');

// One freely editable vehicle field with a dropdown arrow button offering two preset values (new & existing records).
storage.delete('gps-speedometer-preview-v2');
app=launch();app.advance(2500);
app.get('btn1').events.click();app.advance(125);
app.get('velocityListUl').children[0].children.at(-2).events.click();
assert.equal(app.get('recordDialog').open,true);
assert.equal(app.get('recordVehicle').value,'');
assert.equal(app.get('recordVehicleMenu').hidden,true);
assert.equal(app.get('recordVehicleMenu').children.length,2);
assert.deepEqual(app.get('recordVehicleMenu').children.map(o=>o.textContent),['REELY Stagger Theo','REELY Stagger Mathias']);
app.get('recordName').value='Stagger Lauf';
app.get('recordVehicleToggle').events.click();
assert.equal(app.get('recordVehicleMenu').hidden,false);
assert.equal(app.get('recordVehicleToggle').getAttribute('aria-expanded'),'true');
app.get('recordVehicleMenu').children[0].events.click();
assert.equal(app.get('recordVehicle').value,'REELY Stagger Theo');
assert.equal(app.get('recordVehicleMenu').hidden,true);
assert.equal(app.get('recordVehicleToggle').getAttribute('aria-expanded'),'false');
app.get('recordForm').events.submit({preventDefault(){}});app.advance(125);
assert.match(app.get('recordList').textContent,/REELY Stagger Theo/);
// Editing an existing record from the record list: dropdown still offers both presets.
app.get('recordList').children[0].children.at(-1).events.click();
assert.equal(app.get('recordVehicle').value,'REELY Stagger Theo');
assert.equal(app.get('recordVehicleMenu').hidden,true);
app.get('recordVehicleToggle').events.click();
assert.equal(app.get('recordVehicleMenu').hidden,false);
assert.equal(app.get('recordVehicleMenu').children[0].getAttribute('aria-selected'),'true');
assert.equal(app.get('recordVehicleMenu').children[1].getAttribute('aria-selected'),'false');
app.get('recordVehicleMenu').children[1].events.click();
assert.equal(app.get('recordVehicle').value,'REELY Stagger Mathias');
assert.equal(app.get('recordVehicleMenu').hidden,true);
// Switching to custom free text and still being able to open the dropdown when editing again.
app.get('recordVehicle').value='Eigenbau Buggy';
app.get('recordVehicle').events.input();
app.get('recordForm').events.submit({preventDefault(){}});app.advance(125);
assert.match(app.get('recordList').textContent,/Eigenbau Buggy/);
// Editing the same record via the temporary run button ("Rekord bearbeiten") also keeps dropdown working.
app.get('velocityListUl').children[0].children.at(-2).events.click();
assert.equal(app.get('recordVehicle').value,'Eigenbau Buggy');
app.get('recordVehicleToggle').events.click();
assert.equal(app.get('recordVehicleMenu').hidden,false);
assert.equal(app.get('recordVehicleMenu').children[0].getAttribute('aria-selected'),'false');
assert.equal(app.get('recordVehicleMenu').children[1].getAttribute('aria-selected'),'false');
app.get('recordVehicleMenu').children[0].events.click();
assert.equal(app.get('recordVehicle').value,'REELY Stagger Theo');
app.get('recordCancel').events.click();
assert.equal(app.get('recordDialog').open,false);
assert.doesNotMatch(html,/recordVehiclePreset/);
assert.doesNotMatch(html,/<datalist\b/);
assert.match(html,/id="recordVehicleToggle"/);
assert.match(html,/id="recordVehicleMenu"/);
console.log('PASS: single vehicle combobox works for new & existing records with dropdown presets and free text.');

// Unlimited run storage retains early sprint metrics past 60s while Live card displays the last 60s.
storage.delete('gps-speedometer-preview-v2');
app=launch();
app.document.body.children[0].children[1].events.click(); // Pause simulator GPS
app.advance(200);
[0,30,60,90,60,30,0].forEach(v=>{
    app.receiveRaw('fix_Ja');
    app.receiveRaw('curVelocity_'+v.toFixed(2));
    app.advance(250);
});
// Advance 65 seconds of standstill (0 km/h) so the sprint is older than the 60s live view window.
for (let k=0;k<65;k++) {
    app.receiveRaw('fix_Ja');
    app.receiveRaw('curVelocity_0.00');
    app.advance(1000);
}
assert.match(app.get('telemetrySvg').innerHTML,/>−60 s</);
assert.match(app.get('telemetrySvg').innerHTML,/>Jetzt</);
assert.equal(app.get('zeroToPeakValue').textContent,'0,75 s');
assert.equal(app.get('sprintValue').textContent,'0,67 s');
assert.equal(app.get('brakeValue').textContent,'0,67 s');
app.get('telemetryChart').events.click();
assert.match(app.get('graphViewMeta').textContent,/65,\d s/);
assert.match(app.get('graphDetailSvg').innerHTML,/>−66 s</);
console.log('PASS: unlimited run trace retains all samples and run-best metrics past 60s while Live preview shows the last 60s.');
