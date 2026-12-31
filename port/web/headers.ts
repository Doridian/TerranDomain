// A service worker: threads need two headers that hosts for plain files, as GitHub Pages, don't send. It adds them.
const worker = self as unknown as ServiceWorkerGlobalScope;

worker.addEventListener("install", () => { void worker.skipWaiting(); });
worker.addEventListener("activate", (event) => event.waitUntil(worker.clients.claim()));
worker.addEventListener("fetch", (event) => {
    const request = event.request;
    if (request.cache === "only-if-cached" && request.mode !== "same-origin")
        return;
    event.respondWith(fetch(request).then((answer) => {
        if (answer.status === 0)
            return answer;
        const headers = new Headers(answer.headers);
        headers.set("Cross-Origin-Opener-Policy", "same-origin");
        headers.set("Cross-Origin-Embedder-Policy", "require-corp");
        return new Response(answer.body, { status: answer.status, statusText: answer.statusText, headers });
    }));
});
