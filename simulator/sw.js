const CACHE = 'gps-simulator-__VERSION__';
const FILES = __FILES__;
const urls = FILES.map(path => new URL(path, self.registration.scope).href);
self.addEventListener('install', event => {
    event.waitUntil((async () => {
        // A failed download never activates an incomplete release.
        const responses = await Promise.all(urls.map(url => fetch(url, {cache:'reload'}).then(response => {
            if (!response.ok || response.type === 'opaque') throw new Error('Offline package incomplete');
            return response;
        })));
        const cache = await caches.open(CACHE);
        await Promise.all(urls.map((url,index) => cache.put(url,responses[index])));
        await self.skipWaiting();
    })());
});
self.addEventListener('activate', event => event.waitUntil((async () => {
    await self.clients.claim();
    // Retain previous complete release for already open clients until next update.
    const keys = (await caches.keys()).filter(key => key.startsWith('gps-simulator-'));
    await Promise.all(keys.slice(0,-2).filter(key=>key!==CACHE).map(key=>caches.delete(key)));
})()));
self.addEventListener('fetch', event => {
    const url = new URL(event.request.url);
    if (url.origin !== self.location.origin || !url.href.startsWith(self.registration.scope)) return;
    event.respondWith((async () => {
        const cache = await caches.open(CACHE);
        const target = event.request.mode === 'navigate' ? new URL('./index.html',self.registration.scope).href : url.href;
        return await cache.match(target) || new Response('Not in simulator package', {status:404});
    })());
});
self.addEventListener('message', event => {
    if (event.data !== 'OFFLINE_STATUS') return;
    event.waitUntil((async () => {
        const cache = await caches.open(CACHE);
        const complete = (await Promise.all(urls.map(url=>cache.match(url)))).every(Boolean);
        event.ports[0]?.postMessage({complete,version:CACHE});
    })());
});
