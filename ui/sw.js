// Service worker do site. Faz duas coisas:
//  1. deixa o Chrome oferecer "instalar app" (precisa de um SW registrado);
//  2. guarda uma cópia do site, pra ele abrir na arena sem internet.
//
// Estratégia: rede primeiro. Com internet, sempre pega a versão nova (e
// atualiza a cópia); sem internet, usa a última cópia que deu certo. Assim
// um deploy novo no GitHub Pages aparece na hora, sem precisar limpar cache.
const CACHE = 'sumo-auto-v1';

// Só o que é do próprio site e as fontes do Google. O resto passa direto.
function guardavel(url) {
    return url.origin === self.location.origin
        || url.hostname === 'fonts.googleapis.com'
        || url.hostname === 'fonts.gstatic.com';
}

self.addEventListener('install', () => self.skipWaiting());

self.addEventListener('activate', (event) => {
    event.waitUntil((async () => {
        for (const nome of await caches.keys()) {
            if (nome !== CACHE) await caches.delete(nome);
        }
        await self.clients.claim();
    })());
});

self.addEventListener('fetch', (event) => {
    const req = event.request;
    if (req.method !== 'GET') return;
    const url = new URL(req.url);
    if (!guardavel(url)) return;

    event.respondWith((async () => {
        const cache = await caches.open(CACHE);
        try {
            const resp = await fetch(req);
            if (resp.ok || resp.type === 'opaque') cache.put(req, resp.clone());
            return resp;
        } catch (err) {
            // ignoreSearch: com ou sem ?demo, abre a mesma página guardada.
            const guardada = await cache.match(req, { ignoreSearch: true });
            if (guardada) return guardada;
            throw err;
        }
    })());
});
