// What page.ts and library.ts use of what Emscripten makes.

interface GameModule {
    canvas?: HTMLCanvasElement;
    arguments: string[];
    print(text: string): void;
    printErr(text: string): void;
    setStatus?(text: string): void;
    onAbort(what: unknown): void;
    ended(code: number): void;                      // ours: the game has ended (library.ts)
    installer?: File;                               // GOG's, for --unpack
    unpacked?(done: number, all: number): void;     // how many bytes of it
}

// terrandomain.js
declare function startTerranDomain(module: GameModule): Promise<GameModule>;

// in a library
declare function addToLibrary(library: Record<string, unknown>): void;
declare const Module: Partial<GameModule>;
declare const HEAPU8: Uint8Array;
declare const HEAP32: Int32Array;
declare function UTF8ToString(at: number): string;
declare function stackSave(): number;
declare function stackAlloc(size: number): number;
declare function stackRestore(stack: number): void;
declare function _free(at: number): void;
// our own, from C++ and of library.ts itself
type NetworkSocket = { url: string; inbox: number; socket: WebSocket | undefined; opened: number; waiting: Uint8Array<ArrayBuffer>[] };
declare function _NetworkWebHear(inbox: number, data: number, size: number): void;
declare const NetworkSockets: Map<number, NetworkSocket>;
declare function NetworkConnect(one: NetworkSocket): void;
declare const process: { exit(code: number): never } | undefined;       // Node's, in the tests' programs
