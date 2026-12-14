(() => {
    const status=document.createElement('aside');
    status.setAttribute('role','status');
    status.style.cssText='padding:12px;text-align:center;color:#b9f578;font:14px system-ui';
    status.textContent='Offline-Paket wird installiert …';
    document.body.prepend(status);
    async function check() {
        const controller=navigator.serviceWorker.controller;
        if(!controller)return;
        const channel=new MessageChannel();
        channel.port1.onmessage=event=>{
            status.textContent=event.data.complete ? 'Offline bereit · GPS Simulator' : 'Offline-Paket unvollständig – online neu laden';
            channel.port1.close();
        };
        controller.postMessage('OFFLINE_STATUS',[channel.port2]);
    }
    if(!('serviceWorker' in navigator)){status.textContent='Offline-Modus wird hier nicht unterstützt';return;}
    navigator.serviceWorker.addEventListener('controllerchange',check);
    navigator.serviceWorker.register('./sw.js',{scope:'./',updateViaCache:'none'})
        .then(async registration=>{await navigator.serviceWorker.ready;await check();registration.update().catch(()=>{});})
        .catch(()=>{status.textContent='Offline-Installation fehlgeschlagen – online erneut laden';});
})();
