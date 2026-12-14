const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const project = process.argv[2];
const code = fs.readFileSync(path.join(project,'include/html_code.h'),'utf8').match(/<script>([\s\S]*?)<\/script>/)[1];
function harness() {
    let now=10000, nextTimer=0, failConstructor=false, attempts=0;
    const timers=new Map(), elements=new Map(), sockets=[], windowEvents=new Map(), docEvents=new Map();
    function element() {
        const attrs={};
        let own='';
        return {style:{},children:[],events:{},setAttribute(k,v){attrs[k]=String(v);},getAttribute(k){return attrs[k]??null;},removeAttribute(k){delete attrs[k];},classList:{toggle(){},add(){}},
            set textContent(value){own=String(value);this.children=[];},
            get textContent(){return own+this.children.map(v=>typeof v==='string'?v:v.textContent).join('');},
            append(...nodes){this.children.push(...nodes);},prepend(node){this.children.unshift(node);},
            addEventListener(name,fn){this.events[name]=fn;}};
    }
    const get=id=>{if(!elements.has(id))elements.set(id,element());return elements.get(id);};
    const listen=(map,name,fn)=>{if(!map.has(name))map.set(name,[]);map.get(name).push(fn);};
    const fire=(map,name,event={})=>(map.get(name)||[]).forEach(fn=>fn(event));
    const document={hidden:false,getElementById:get,createElement:element,createTextNode:text=>({textContent:text}),addEventListener:(name,fn)=>listen(docEvents,name,fn)};
    document.documentElement={lang:'de'};
    document.querySelectorAll=selector=>{
        const key=selector.slice(1,-1), found=new Set();
        function walk(node){ if (!node || typeof node==='string') return; if(node.getAttribute?.(key)!==null && node.getAttribute?.(key)!==undefined) found.add(node); (node.children||[]).forEach(walk); }
        elements.forEach(walk); if(document.body) walk(document.body);
        return [...found];
    };
    class Socket {
        constructor(url){attempts++;if(failConstructor)throw new Error('network unavailable');this.url=url;this.readyState=0;this.sent=[];sockets.push(this);}
        open(){this.readyState=1;this.onopen?.();}
        emit(data){this.onmessage?.({data});}
        send(data){if(this.failSend)throw new Error('link lost');this.sent.push(data);}
        close(){this.readyState=2;} // Deliberately never finishes closing.
    }
    const schedule=(fn,delay,interval)=>{const id=++nextTimer;timers.set(id,{fn,at:now+delay,interval});return id;};
    class Clock extends Date{static now(){return now;}}
    const context={document,Date:Clock,WebSocket:Socket,location:{protocol:'http:',hostname:'speedometer.local',reload(){throw new Error('Unexpected page reload');}},
        setTimeout:(fn,delay)=>schedule(fn,delay,0),clearTimeout:id=>timers.delete(id),
        setInterval:(fn,delay)=>schedule(fn,delay,delay),clearInterval:id=>timers.delete(id),
        addEventListener:(name,fn)=>listen(windowEvents,name,fn),console};
    context.Event=class { constructor(type){this.type=type;} };
    context.dispatchEvent=event=>fire(windowEvents,event.type,event);
    context.window=context;
    vm.runInNewContext(code,context);
    return {get,sockets,document,fireWindow:(name,event)=>fire(windowEvents,name,event),fireDocument:name=>fire(docEvents,name),
        jump:ms=>{now+=ms;},failConstructor:value=>{failConstructor=value;},attempts:()=>attempts,
        advance(ms){const until=now+ms;while(true){const due=[...timers.entries()].filter(([,v])=>v.at<=until).sort((a,b)=>a[1].at-b[1].at)[0];if(!due)break;const[id,t]=due;now=Math.max(now,t.at);timers.delete(id);if(t.interval)timers.set(id,{...t,at:now+t.interval});t.fn();}now=until;}};
}
const peak='42.00|90|12|0.80|20|2000';
const seed=socket=>{socket.open();socket.emit('runMax_'+peak);socket.emit('time_1');socket.emit('fix_Ja');socket.emit('curVelocity_20.00');};

// A CONNECTING socket must not stall retries, even if close() never completes.
let app=harness();
app.advance(4001);assert.equal(app.get('btn1').disabled,true);
app.advance(2000);assert.equal(app.sockets.length,2);
seed(app.sockets[1]);assert.equal(app.get('connectionText').textContent,'Verbunden');

// Missed close/error events are detected from absent uptime messages.
app=harness();seed(app.sockets[0]);
const old=app.sockets[0], lateMessage=old.onmessage, lateClose=old.onclose;
app.advance(7001);assert.equal(app.get('currentVelocity').textContent,'—');
app.advance(2000);const current=app.sockets.at(-1);assert.notEqual(current,old);seed(current);
lateMessage({data:'runMax_999.00'});lateClose();
assert.equal(app.get('maxValue').textContent,'42,0');assert.equal(app.get('connectionText').textContent,'Verbunden');

// Frozen mobile page returns, including bfcache and multiple lifecycle events.
app=harness();seed(app.sockets[0]);
app.jump(30000);app.fireDocument('visibilitychange');app.advance(0);
assert.equal(app.sockets.length,2);seed(app.sockets[1]);
app.fireWindow('focus');app.advance(0);assert.equal(app.sockets.length,2);
app.fireWindow('pagehide');const attemptsBefore=app.attempts();app.advance(30000);
assert.equal(app.attempts(),attemptsBefore);
app.fireWindow('pageshow',{persisted:true});app.fireWindow('focus');app.fireDocument('visibilitychange');app.advance(0);
assert.equal(app.attempts(),attemptsBefore+1);seed(app.sockets.at(-1));

// Network returns while the current handshake still hangs: retry immediately.
app=harness();app.advance(100);app.fireWindow('online');app.advance(0);
assert.equal(app.sockets.length,2);seed(app.sockets.at(-1));

// Constructor/send failures recover; pending saves are never replayed.
app=harness();seed(app.sockets[0]);
app.get('btn1').events.click();assert.equal(app.sockets[0].sent.at(-1),'VelocityCaptureAndReset');
app.sockets[0].onerror();app.failConstructor(true);app.advance(6000);
assert(app.attempts()>=3);app.failConstructor(false);app.advance(2000);
const restored=app.sockets.at(-1);seed(restored);restored.emit('velList_'+peak);
assert.deepEqual(restored.sent,['VelocityListRequest']);assert.equal(app.get('velocityListUl').children.length,1);
assert.equal(app.sockets.reduce((n,s)=>n+s.sent.filter(v=>v==='VelocityCaptureAndReset').length,0),1);
restored.failSend=true;assert.doesNotThrow(()=>app.get('btn1').events.click());
assert.equal(app.get('btn1').disabled,true);app.advance(2000);seed(app.sockets.at(-1));
assert.equal(app.get('connectionText').textContent,'Verbunden');
console.log('PASS: CONNECTING timeout, silent dead OPEN socket, hanging close, obsolete callbacks, iOS visibility/pageshow/pagehide, online recovery, constructor/send errors and no save replay.');

app=harness();seed(app.sockets[0]);
app.sockets[0].emit('sats_9');app.sockets[0].emit('curVelocity_Kein GPS Signal');
app.sockets[0].emit('diag_'+JSON.stringify({ready:true,simulated:false,rates:[10,10,10,0],hdop:2.4,rmcAge:20,ggaAge:20,reason:'hdopHigh'}));
assert.equal(app.get('fix').textContent,'Ja');
assert.equal(app.get('gpsStatus').textContent,'GPS-Qualität unzureichend');
assert.equal(app.get('diagHdop').textContent,'2,40');
assert.equal(app.get('diagnosticsReason').textContent,'HDOP über 2,00');
assert.equal(app.get('diagRmcAge').textContent,'20 ms');
assert.equal(app.get('diagQualified').textContent,'0,0 Hz');
app.sockets[0].onerror();
assert.equal(app.get('diagHdop').textContent,'—');
assert.equal(app.get('diagnosticsReason').textContent,'');
console.log('PASS: real-hardware symptom explained by HDOP, precise UI status and cleared diagnostics on disconnect.');
