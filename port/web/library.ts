// What the port's C++ asks of the page or of Node.
addToLibrary({
    // Sockets.cpp: WebSockets by their numbers, whose messages are datagrams. What is sent before one is open waits, one that
    // is closed is opened again, and like a network they lose what is too much
    $NetworkSockets: "new Map()",
    $NetworkConnect__deps: ["NetworkWebHear", "$stackSave", "$stackAlloc", "$stackRestore"],
    $NetworkConnect: (one: NetworkSocket): void => {
        one.opened = Date.now();
        let socket: WebSocket;
        try {
            socket = new WebSocket(one.url);
        } catch {
            return;                                 // an address that isn't one
        }
        one.socket = socket;
        socket.binaryType = "arraybuffer";
        socket.onopen = (): void => {
            for (const data of one.waiting.splice(0))
                socket.send(data);
        };
        socket.onclose = (): void => {
            if (one.socket === socket)
                one.socket = undefined;
        };
        socket.onmessage = (event: MessageEvent<unknown>): void => {
            if (one.socket !== socket || !(event.data instanceof ArrayBuffer) || event.data.byteLength > 2048)
                return;
            const stack = stackSave();
            const at = stackAlloc(event.data.byteLength);
            HEAPU8.set(new Uint8Array(event.data), at);
            _NetworkWebHear(one.inbox, at, event.data.byteLength);
            stackRestore(stack);
        };
    },
    NetworkWebOpen__proxy: "sync",
    NetworkWebOpen__sig: "ipp",
    NetworkWebOpen__deps: ["$NetworkSockets", "$NetworkConnect", "$UTF8ToString"],
    NetworkWebOpen: (url: number, inbox: number): number => {
        const number = Math.max(0, ...NetworkSockets.keys()) + 1;
        const one: NetworkSocket = { url: UTF8ToString(url), inbox, socket: undefined, opened: 0, waiting: [] };
        NetworkSockets.set(number, one);
        NetworkConnect(one);
        return number;
    },
    NetworkWebSend__proxy: "async",
    NetworkWebSend__sig: "vipi",
    NetworkWebSend__deps: ["$NetworkSockets", "$NetworkConnect", "free"],
    NetworkWebSend: (number: number, at: number, size: number): void => {
        const data = new Uint8Array(HEAPU8.slice(at, at + size));
        _free(at);
        const one = NetworkSockets.get(number);
        if (!one)
            return;
        if (!one.socket && Date.now() - one.opened > 1000)
            NetworkConnect(one);
        if (one.socket?.readyState === WebSocket.OPEN) {
            if (one.socket.bufferedAmount < 65536)
                one.socket.send(data);
        } else if (one.waiting.length < 32)
            one.waiting.push(data);
    },
    NetworkWebClose__proxy: "sync",
    NetworkWebClose__sig: "vi",
    NetworkWebClose__deps: ["$NetworkSockets"],
    NetworkWebClose: (number: number): void => {
        const one = NetworkSockets.get(number);
        NetworkSockets.delete(number);
        const socket = one?.socket;
        if (one)
            one.socket = undefined;
        socket?.close();
    },
    // terrandomain.cpp: GOG's installer, as the player has chosen it. It's read while the program's thread waits
    InstallerWebGetSize__proxy: "sync",
    InstallerWebGetSize__sig: "d",
    InstallerWebGetSize: (): number => Module.installer?.size ?? 0,
    InstallerWebRead__proxy: "async",
    InstallerWebRead__sig: "vdppp",
    InstallerWebRead: (at: number, to: number, size: number, answer: number): void => {
        const tell = (value: number): void => {
            Atomics.store(HEAP32, answer >> 2, value);
            Atomics.notify(HEAP32, answer >> 2);
        };
        const part = Module.installer?.slice(at, at + size);
        if (!part) {
            tell(-1);
            return;
        }
        part.arrayBuffer().then((data) => {
            HEAPU8.set(new Uint8Array(data), to);
            tell(data.byteLength === size ? 1 : -1);
        }).catch(() => tell(-1));
    },
    InstallerWebTell__proxy: "async",
    InstallerWebTell__sig: "vdd",
    InstallerWebTell: (done: number, all: number): void => { Module.unpacked?.(done, all); },
    // Host.cpp: ends the program, which the C library only does for its own worker
    HostEndProgram__proxy: "sync",
    HostEndProgram__sig: "vi",
    HostEndProgram: (code: number): void => {
        if (typeof process === "object")
            process.exit(code);
        Module.ended?.(code);
    },
});
