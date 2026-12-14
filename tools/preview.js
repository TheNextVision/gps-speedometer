// Local-only simulation. The ESP uses real, checksum-verified RMC/GGA samples.
(() => {
    // Likely M10 rate, not yet hardware-verified. Matches include/GpsConfig.h.
    const ASSUMED_GPS_UPDATE_RATE_HZ = 10;
    const SAMPLE_INTERVAL_MS = 1000 / ASSUMED_GPS_UPDATE_RATE_HZ;
    let otaUntil=0;
    const otaPayload=()=> 'ota_'+JSON.stringify({active:Date.now()<otaUntil,busy:false,progress:0,seconds:Math.max(0,Math.ceil((otaUntil-Date.now())/1000)),error:''});
    const storageKey = 'gps-speedometer-preview-v2';
    let saved = {};
    try { saved = JSON.parse(sessionStorage.getItem(storageKey) || '{}') || {}; } catch (_) {}
    const newBootTag=()=>Array.from({length:2},()=>Math.floor(Math.random()*0x100000000).toString(16).padStart(8,'0')).join('');
    const state = {
        bootTag:saved.bootTag || newBootTag(),
        started: Number(saved.started) || Date.now(),
        history: Array.isArray(saved.history) ? saved.history.map(item => typeof item === 'number' ? {speed:item, quality:null} : item) : [],
        nextSourceIndex:Number(saved.nextSourceIndex) || 1,
        maximum: Number(saved.maximum) || 0,
        observed:saved.observed || (saved.hasMaximum ? {speed:Number(saved.maximum),...saved.maxQuality} : null),
        maxQuality: saved.maxQuality || null,
        signal: saved.signal !== false,
        poor: saved.poor === true,
        marginal: saved.marginal === true,
        hasMaximum: saved.hasMaximum === true,
        accuracyPoor:saved.accuracyPoor===true, provideAccuracy:saved.provideAccuracy!==false,seenAccuracy:saved.seenAccuracy===true,
    };
    state.history.forEach((peak,index)=>{ if (!peak.source) peak.source=state.bootTag+':'+(index+1); });
    state.nextSourceIndex=Math.max(state.nextSourceIndex,...state.history.map(peak=>Number(peak.source.split(':')[1])+1));
    const recordStorageKey='gps-speedometer-records-v1';
    let recordState={nextId:1,items:[]}, recordWritable=true;
    try {
        const stored=localStorage.getItem(recordStorageKey);
        if (stored) {
            const parsed=JSON.parse(stored);
            if (!Number.isInteger(parsed.nextId) || !Array.isArray(parsed.items) || parsed.items.length>20) throw new Error('Invalid records');
            recordState=parsed;
        }
    } catch (_) { recordWritable=false; }
    function recordsPayload() { return 'records_'+JSON.stringify({limit:20,writable:recordWritable,recoverable:!recordWritable,items:recordState.items}); }
    function recordCommand(socket,message) {
        let fields;
        try { fields=message.split('|').map(decodeURIComponent); } catch (_) { return; }
        const [command,request,key,name,vehicle,date]=fields;
        const reply=(ok,error='')=>socket.emit('recordResult_'+JSON.stringify({request,ok,error}));
        if (command==='RecordInitialize' && fields.length===3 && key==='ERASE' && !recordWritable) {
            const empty={nextId:1,items:[]};
            try { localStorage.setItem(recordStorageKey,JSON.stringify(empty)); } catch (_) { return reply(false,'write'); }
            recordState=empty; recordWritable=true;
            for (const client of sockets) if (client.readyState===1) client.emit(recordsPayload());
            return reply(true);
        }
        if (!recordWritable) return reply(false,'storage');
        const candidate=JSON.parse(JSON.stringify(recordState));
        if (command==='RecordDelete' && fields.length===3) {
            const index=candidate.items.findIndex(item=>String(item.id)===key);
            if (index<0) return reply(false,'missing');
            candidate.items.splice(index,1);
        } else if ((command==='RecordSave' || command==='RecordUpdate') && fields.length===6) {
            const bytes=value=>unescape(encodeURIComponent(value)).length;
            const d=new Date(date+'T00:00:00Z');
            if (!name.trim() || bytes(name)>80 || bytes(vehicle)>48 || /[\x00-\x1f\x7f]/.test(name+vehicle) || !/^\d{4}-\d{2}-\d{2}$/.test(date) || !Number.isFinite(d.getTime()) || d.toISOString().slice(0,10)!==date || Number(date.slice(0,4))<2000) return reply(false,'invalid');
            let record;
            if (command==='RecordSave') {
                const peak=state.history.find(item=>item.source===key);
                if(peak?.qualified===false)return reply(false,'unqualified');
                if (!peak || !key.startsWith(state.bootTag+':')) return reply(false,'missing');
                record=candidate.items.find(item=>item.source===key);
                if (!record) {
                    if (candidate.items.length>=20) return reply(false,'full');
                    record={id:candidate.nextId++,source:key,speed:peak.speed,quality:peak.quality};
                    candidate.items.push(record);
                }
            } else record=candidate.items.find(item=>String(item.id)===key);
            if (!record) return reply(false,'missing');
            Object.assign(record,{name,vehicle,date});
        } else return reply(false,'invalid');
        try {
            if (JSON.stringify(candidate)!==JSON.stringify(recordState)) localStorage.setItem(recordStorageKey,JSON.stringify(candidate));
        } catch (_) { return reply(false,'write'); }
        recordState=candidate;
        for (const client of sockets) if (client.readyState===1) client.emit(recordsPayload());
        reply(true);
    }

    let stableSince = null, lastGoodAt = null, lastDataAt=null;
    let wifiAvailable = true;
    let booting = false;
    const DEVICE_REBOOT_MS = 2500;
    const sockets = new Set();
    function save() {
        try { sessionStorage.setItem(storageKey, JSON.stringify(state)); } catch (_) {}
    }
    const clamp01 = value => Math.max(0, Math.min(1, value));
    function reception(now) {
        const t = (now - state.started) / 1000;
        const sats = state.poor ? 3 : state.marginal ? 6 : 10 + Math.floor(2 * (0.5 + 0.5 * Math.sin(t / 17)));
        const hdop = state.poor ? 3.5 : state.marginal ? 1.95 : 0.7 + 0.2 * (0.5 + 0.5 * Math.cos(t / 13));
        const age = state.marginal ? 450 : 20;
        if(state.provideAccuracy)state.seenAccuracy=true;
        const speedAccuracy=state.accuracyPoor ? 0.8 : state.marginal ? 0.48 : 0.1;
        const valid = state.signal && !(state.seenAccuracy && !state.provideAccuracy) && sats >= 6 && (state.provideAccuracy ? speedAccuracy<=0.5 : hdop<=2) && age <= 500;
        if (!valid) { stableSince = lastGoodAt = null; return {valid, sats}; }
        if (stableSince === null || lastGoodAt === null || now - lastGoodAt > 500) stableSince = now;
        lastGoodAt = now;
        const stable = Math.min(2000, Math.max(0, now - stableSince));
        const score = Math.round(40 * (state.provideAccuracy ? clamp01(1-speedAccuracy/0.5) : clamp01((2 - hdop) / 1.3)) + 25 * clamp01((sats - 6) / 6) + 10 * clamp01(1 - age / 500) + 25 * stable / 2000);
        return {valid, sats, quality:{score, sats, hdop, age, stable,...(state.provideAccuracy?{speedAccuracy}:{})}};
    }
    function currentSpeed(now) {
        const u = ((now - state.started) / 1000) % 16;
        if (u < 0.3) return 0;
        if (u < 4.3) return 92 * (1 - Math.pow(1 - (u - 0.3) / 4, 1.85));
        if (u < 5.5) return 92 + 1.5 * Math.sin(((u - 4.3) / 1.2) * Math.PI);
        if (u < 8.5) return 92 * Math.pow(1 - (u - 5.5) / 3, 1.35);
        if (u < 10) return 0;
        if (u < 12.2) return 58 * (1 - Math.pow(1 - (u - 10) / 2.2, 1.7));
        if (u < 14.4) return 58 * Math.pow(1 - (u - 12.2) / 2.2, 1.3);
        return 0;
    }
    function payload(peak) {
        const q=peak.quality;
        const base=Number(peak.speed).toFixed(2)+(q?'|'+[q.score,q.sats,q.hdop.toFixed(2),q.age,q.stable].join('|'):'');
        const accuracy=Number.isFinite(q?.speedAccuracy)?q.speedAccuracy:null;
        return base+(q && (peak.source || accuracy!==null)?'|'+(peak.source||''):'')+(accuracy!==null?'|'+accuracy.toFixed(3):'');
    }
    let diagnosticStarted=Date.now(), diagnosticSamples=[];
    let latestReading = null;
    function sampleMeasurement() {
        // Only the sampling timer calls this. Browser timer jitter must not
        // discard a sample because it arrived just under 100 ms after the last.
            const now = Date.now(), speed = currentSpeed(now), sample = reception(now);
            if (sample.valid) {
                if (!state.hasMaximum || speed > state.maximum || (speed === state.maximum && sample.quality.score > (state.maxQuality?.score ?? -1))) {
                    state.maximum = speed;
                    state.maxQuality = {...sample.quality};
                }
                state.hasMaximum = true;
            }
        diagnosticSamples.push({at:now,good:sample.valid});
        diagnosticSamples=diagnosticSamples.filter(item=>now-item.at<10000);
        if(state.signal && (!state.observed || speed>state.observed.speed)) {
            const q=sample.quality || {score:0,sats:sample.sats,hdop:state.poor?3.5:0,age:20,stable:0};
            const accuracy=state.provideAccuracy?(state.accuracyPoor?0.8:state.marginal?0.48:0.1):null;
            const score=Math.round(40*(accuracy!==null?clamp01(1-accuracy/0.5):(q.hdop>0?clamp01((2-q.hdop)/1.3):0))+25*clamp01((q.sats-6)/6)+10*clamp01(1-q.age/500)+25*clamp01(q.stable/2000));
            state.observed={...q,score,speed,speedAccuracy:accuracy};
        }
        latestReading = {now, speed, sample};
        save();
        return latestReading;
    }
    class PreviewWebSocket {
        constructor(url) {
            this.url = url;
            this.readyState = 0;
            sockets.add(this);
            this.openTimer = setTimeout(() => {
                if (booting || !wifiAvailable || this.readyState !== 0) return;
                this.readyState = 1;
                this.onopen?.({target:this});
                this.update();
            }, 0);
        }
        emit(data) { this.onmessage?.({data}); }
        emitRunMaximum() {
            const observed=JSON.stringify(state.observed);
            if(observed!==this.lastObserved) { this.lastObserved=observed;this.emit('runObserved_'+observed); }
            const value = state.hasMaximum ? payload({speed:state.maximum, quality:state.maxQuality}) : 'unavailable';
            if (value !== this.lastRunPayload) {
                this.lastRunPayload = value;
                this.emit('runMax_' + value);
            }
        }
        update(reading = latestReading) {
            if (!reading || booting || !wifiAvailable || this.readyState !== 1) return;
            const {now, speed, sample} = reading;
            if (!this.lastDiagnosticAt || now-this.lastDiagnosticAt>=1000) {
                this.lastDiagnosticAt=now;
                const count=diagnosticSamples.length/10, good=diagnosticSamples.filter(item=>item.good).length/10;
                this.emit('battery_'+JSON.stringify({valid:true,voltage:3.85,percent:50,raw:804,filteredRaw:803.8}));
                this.emit('diag_'+JSON.stringify({ready:now-diagnosticStarted>=10000,simulated:true,rates:[count,count,count,good,state.provideAccuracy?count:0],hdop:state.poor?3.5:state.marginal?1.95:sample.quality?.hdop??null,dataAge:lastDataAt===null?null:now-lastDataAt,rmcAge:20,ggaAge:20,speedAccuracy:state.provideAccuracy && state.signal ? (state.accuracyPoor?0.8:state.marginal?0.48:0.1):null,speedAccuracyLimit:0.5,basis:state.seenAccuracy?'sAcc':'HDOP',reason:state.seenAccuracy && !state.provideAccuracy?'accuracyStale':!state.signal?'fix':state.poor?'satellites':state.provideAccuracy && state.accuracyPoor?'accuracyHigh':'ready'}));
            }
            this.emitRunMaximum();
            this.emit(otaPayload());
            this.emit('time_' + Math.floor((now - state.started) / 1000));
            this.emit('fix_' + (state.signal ? 'Ja' : 'Kein GPS Signal'));
            this.emit('sats_' + (state.signal ? sample.sats : 'Kein GPS Signal'));
            this.emit('curVelocity_' + (state.signal ? speed.toFixed(2) : 'Kein GPS Signal'));
            save();
        }
        send(message) {
            if(message.startsWith('OTAEnable|')){otaUntil=Date.now()+300000;this.emit(otaPayload());return;}
            if(message==='OTADisable'){otaUntil=0;this.emit(otaPayload());return;}
            if(message==='OTAStatus'){this.emit(otaPayload());return;}
            if (booting || !wifiAvailable || this.readyState !== 1) throw new Error('Wi-Fi disconnected');
            setTimeout(() => {
                if (booting || !wifiAvailable || this.readyState !== 1) return;
                if(message.startsWith('DeviceLanguage|')) {
                    const language=message.slice(15); if(language!=='de' && language!=='en')return;
                    let ok=true;try{localStorage.setItem('gps-device-language',language);}catch(_){ok=false;}
                    this.emit('deviceLanguage_'+JSON.stringify({language:ok?language:(localStorage.getItem('gps-device-language')||'de'),ok}));
                } else if (message === 'VelocityListRequest') {
                    this.emit('deviceLanguage_'+JSON.stringify({language:localStorage.getItem('gps-device-language')||'de',ok:true}));
                    state.history.forEach(peak => { if(peak.observed)this.emit('observedHistory_'+JSON.stringify({...peak.observed,source:peak.source,qualified:peak.qualified!==false})); this.emit('velList_' + payload(peak)); });
                    this.emit(recordsPayload());
                    this.update();
                } else if (message === 'VelocityRequest' || message === 'VelocityCaptureAndReset') {
                    this.update();
                    if (state.hasMaximum || state.observed) {
                        const peak = {source:state.bootTag+':'+state.nextSourceIndex++,speed:state.hasMaximum?state.maximum:state.observed.speed, quality:state.hasMaximum && state.maxQuality ? {...state.maxQuality} : {...state.observed},qualified:state.hasMaximum,observed:state.observed};
                        state.history.push(peak);
                        if (message === 'VelocityCaptureAndReset') {
                            state.maximum = 0; state.observed=null;
                            state.maxQuality = null;
                            state.hasMaximum = false;
                            stableSince = lastGoodAt = null;
                        }
                        this.emitRunMaximum();
                        if(peak.observed)this.emit('observedHistory_'+JSON.stringify({...peak.observed,source:peak.source,qualified:peak.qualified}));
                        this.emit('velocity_' + payload(peak));
                    } else this.emit('velocity_unavailable');
                } else if (message.startsWith('HistoryDelete|')) {
                    const source=message.slice(14);
                    if (!source.startsWith(state.bootTag+':')) return;
                    state.history=state.history.filter(peak=>peak.source!==source);
                    for(const client of sockets) if(client.readyState===1) client.emit('historyDeleted_'+source);
                } else if (message.startsWith('Record')) {
                    recordCommand(this,message);
                } else if (message === 'VelocityReset') {
                    state.maximum = 0; state.observed=null;
                    state.maxQuality = null;
                    state.hasMaximum = false;
                    stableSince = lastGoodAt = null;
                    this.emitRunMaximum();
                }
                save();
            }, 120);
        }
        close() {
            if (this.readyState === 3) return;
            clearTimeout(this.openTimer);
            clearInterval(this.timer);
            sockets.delete(this);
            this.readyState = 3;
            this.onclose?.({target:this});
        }
    }
    // The simulated ESP keeps measuring even while no browser can reach it.
    setInterval(() => {
        if (booting) return;
        if(state.signal && (!state.seenAccuracy || state.provideAccuracy)) lastDataAt=Date.now();
        const reading = sampleMeasurement();
        for (const socket of sockets) if (socket.readyState === 1) socket.update(reading);
    }, SAMPLE_INTERVAL_MS);
    window.WebSocket = PreviewWebSocket;
    document.addEventListener('DOMContentLoaded', () => {
        const banner = document.createElement('aside');
        banner.className = 'preview-banner';
        const caption=document.createElement('span'); banner.append(caption);
        const t=key=>window.rcSpeedI18n?.t(key) || key;
        const signal = document.createElement('button');
        const poor = document.createElement('button');
        const marginal = document.createElement('button');
        [signal, poor, marginal].forEach(button => { button.type = 'button'; });
        function labels() {
            caption.textContent=t('Lokale Vorschau · Simulierte GPS-Daten · ');
            signal.textContent=t(state.signal ? 'GPS-Ausfall simulieren' : 'GPS-Signal einschalten');
            poor.textContent=t(state.poor ? 'Guten Empfang simulieren' : 'Schlechten Empfang simulieren');
            marginal.textContent=t(state.marginal ? 'Grenzwertigen Empfang beenden' : 'Grenzwertigen Empfang simulieren');
            wifi.textContent=t(wifiAvailable ? 'WLAN-Ausfall simulieren' : 'WLAN wiederherstellen');
            reboot.textContent=t(booting ? 'ESP startet …' : 'ESP neu starten');
        }
        signal.addEventListener('click', () => {
            state.signal = !state.signal;
            if (!state.signal) stableSince = lastGoodAt = null;
            save(); labels();
        });
        poor.addEventListener('click', () => {
            state.poor = !state.poor; state.marginal = false;
            stableSince = lastGoodAt = null;
            save(); labels();
        });
        marginal.addEventListener('click', () => {
            state.marginal = !state.marginal; state.poor = false; state.signal = true;
            stableSince = lastGoodAt = null;
            save(); labels();
        });
        const wifi = document.createElement('button');
        wifi.type = 'button';
        wifi.textContent = t('WLAN-Ausfall simulieren');
        wifi.addEventListener('click', () => {
            if (booting) return;
            wifiAvailable = !wifiAvailable;
            labels();
            if (!wifiAvailable) {
                [...sockets].forEach(socket => socket.close());
            } else {
                window.dispatchEvent(new Event('online'));
            }
        });
        const reboot = document.createElement('button');
        reboot.type = 'button';
        reboot.textContent = t('ESP neu starten');
        reboot.addEventListener('click', () => {
            if (booting) return;
            booting = true;otaUntil=0;
            reboot.disabled = wifi.disabled = true;
            labels();
            // Model volatile ESP RAM, not a browser or iPhone restart.
            diagnosticSamples=[]; diagnosticStarted=Date.now();
            state.seenAccuracy=false;
            state.bootTag=newBootTag();
            state.started = Date.now();
            state.history = []; lastDataAt=null;
            state.maximum = 0; state.observed=null;
            state.maxQuality = null;
            state.hasMaximum = false;
            stableSince = lastGoodAt = latestReading = null;
            save();
            [...sockets].forEach(socket => socket.close());
            setTimeout(() => {
                booting = false;
                reboot.disabled = wifi.disabled = false;
                reboot.textContent = t('ESP neu starten');
                // A device reboot does not cancel a separately simulated range loss.
                if (wifiAvailable) window.dispatchEvent(new Event('online'));
            }, DEVICE_REBOOT_MS);
        });
        labels();
        window.addEventListener('languagechange',labels);
        banner.append(signal, poor, marginal, wifi, reboot);
        const accuracyButton=document.createElement('button'); accuracyButton.type='button';
        const ubxButton=document.createElement('button'); ubxButton.type='button';
        function accuracyLabels() {
            accuracyButton.textContent=t(state.accuracyPoor?'Genaue Geschwindigkeit simulieren':'Hohe Geschwindigkeitsunsicherheit simulieren');
            ubxButton.textContent=t(state.provideAccuracy?'UBX-Ausfall simulieren':'UBX einschalten');
        }
        accuracyButton.addEventListener('click',()=>{state.accuracyPoor=!state.accuracyPoor;stableSince=lastGoodAt=null;save();accuracyLabels();});
        ubxButton.addEventListener('click',()=>{state.provideAccuracy=!state.provideAccuracy;stableSince=lastGoodAt=null;save();accuracyLabels();});
        window.addEventListener('languagechange',accuracyLabels);accuracyLabels();banner.append(accuracyButton,ubxButton);
        document.body.prepend(banner);
    });
})();
