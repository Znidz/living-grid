// Keeps a copy of the page so it opens without a connection. A new build has a new name and replaces the old copy.
const NAME='living-grid-b20e665afa';
self.addEventListener('install',e=>e.waitUntil(caches.open(NAME).then(c=>c.addAll(['./','manifest.json','icon-192.png','icon-512.png'])).then(()=>self.skipWaiting())));
self.addEventListener('activate',e=>e.waitUntil(caches.keys().then(k=>Promise.all(k.filter(n=>n.startsWith('living-grid-')&&n!==NAME).map(n=>caches.delete(n)))).then(()=>self.clients.claim())));
self.addEventListener('fetch',e=>{if(e.request.method==='GET'&&new URL(e.request.url).origin===location.origin)e.respondWith(fetch(e.request).catch(()=>caches.match(e.request,{ignoreSearch:true})))});
