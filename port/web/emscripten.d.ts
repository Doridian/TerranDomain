// What page.ts and library.ts use of what Emscripten makes.

interface GameModule {
    canvas: HTMLCanvasElement;
    arguments: string[];
    print(text: string): void;
    printErr(text: string): void;
    setStatus(text: string): void;
    onAbort(what: unknown): void;
    ended(code: number): void;                      // ours: the game has ended (library.ts)
}

// terrandomain.js
declare function startTerranDomain(module: GameModule): Promise<GameModule>;

// in a library
declare function addToLibrary(library: Record<string, unknown>): void;
declare const Module: Partial<GameModule>;
declare const process: { exit(code: number): never } | undefined;       // Node's, in the tests' programs
