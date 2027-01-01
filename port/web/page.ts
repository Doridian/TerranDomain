// The page around the game: threads' headers, the player's files into the browser's storage, and the start.
"use strict";

const kFolder = "TerranDomain";             // in the origin's storage, with game/ and own/
const kDone = "copied";                     // a file that is there once all others are
type Chosen = { file: File; path: string[] };

function at<Kind extends HTMLElement>(id: string, kind: new () => Kind): Kind {
    const found = document.getElementById(id);
    if (!(found instanceof kind))
        throw new Error(`the page has no ${id}`);
    return found;
}
const last = (path: string[]): string => path[path.length - 1] ?? "";

function tell(text: string): void { at("state", HTMLElement).textContent = text; }

function fail(error: unknown): void {
    at("problem", HTMLElement).textContent = error instanceof Error ? error.message : String(error);
    at("menu", HTMLElement).hidden = false;
    at("canvas", HTMLCanvasElement).style.display = "none";
}

async function folder(): Promise<FileSystemDirectoryHandle> {
    const root = await navigator.storage.getDirectory();
    return root.getDirectoryHandle(kFolder, { create: true });
}

async function isCopied(): Promise<boolean> {
    return (await folder()).getFileHandle(kDone).then(() => true, () => false);
}

async function show(): Promise<void> {
    const isThere = await isCopied();
    at("choose", HTMLElement).hidden = isThere;
    at("ready", HTMLElement).hidden = !isThere;
    tell(isThere ? "The game's files are here." : "The game's files aren't here yet.");
}

// The files below the folder that has Language.dll, without what only Windows runs
function wanted(files: File[]): Chosen[] {
    const paths = files.map((file) => ({ file, path: file.webkitRelativePath.split("/") }));
    const mark = paths.filter(({ path }) => last(path).toLowerCase() === "language.dll")
        .sort((a, b) => a.path.length - b.path.length)[0];
    if (!mark)
        throw new Error("That isn't Empire Earth's folder: there is no Language.dll in it.");
    const depth = mark.path.length - 1;
    const top = mark.path.slice(0, depth).join("/");
    return paths.filter(({ path }) => path.slice(0, depth).join("/") === top)
        .map(({ file, path }) => ({ file, path: path.slice(depth) }))
        .filter(({ path }) => (path[0] ?? "").toLowerCase() !== "redist" && !last(path).toLowerCase().endsWith(".exe"));
}

// So that a folder that is only half there isn't taken for the game
async function finish(): Promise<void> {
    await (await (await (await folder()).getFileHandle(kDone, { create: true })).createWritable()).close();
    // so that the browser doesn't throw it away when it needs room
    await navigator.storage.persist();
    at("progress", HTMLProgressElement).hidden = true;
}

// GOG's installer, by the program, in a worker of its own
async function unpack(installer: File): Promise<void> {
    const to = await folder();
    await to.removeEntry("game", { recursive: true }).catch(() => {});
    at("choose", HTMLElement).hidden = true;
    at("progress", HTMLProgressElement).hidden = false;
    at("problem", HTMLElement).textContent = "";
    tell("Loading …");
    let said = "";
    const code = await new Promise<number>((resolve, reject) => {
        startTerranDomain({
            arguments: ["--unpack"],
            installer,
            unpacked: (done, all) => {
                at("progress", HTMLProgressElement).value = done / all;
                tell(`Unpacking: ${Math.round(done / 1e6)} of ${Math.round(all / 1e6)} MB`);
            },
            print: (text) => console.log(text),
            printErr: (text) => { console.warn(text); said = text; },
            ended: resolve,
            onAbort: (what) => reject(new Error("Unpacking has stopped: " + what)),
        }).catch(reject);
    });
    at("progress", HTMLProgressElement).hidden = true;
    if (code !== 0) {
        await to.removeEntry("game", { recursive: true }).catch(() => {});
        throw new Error(said || "The installer can't be unpacked.");
    }
    await finish();
    location.reload();          // the program is there once more, for the game
}

async function copy(files: File[]): Promise<void> {
    const list = wanted(files);
    const to = await folder();
    await to.removeEntry("game", { recursive: true }).catch(() => {});
    const game = await to.getDirectoryHandle("game", { create: true });
    const all = list.reduce((sum, { file }) => sum + file.size, 0);
    let done = 0;
    at("choose", HTMLElement).hidden = true;
    at("progress", HTMLProgressElement).hidden = false;
    for (const { file, path } of list) {
        let place = game;
        for (const name of path.slice(0, -1))
            place = await place.getDirectoryHandle(name, { create: true });
        const handle = await place.getFileHandle(last(path), { create: true });
        await file.stream().pipeTo(await handle.createWritable());
        done += file.size;
        at("progress", HTMLProgressElement).value = done / all;
        tell(`Copying: ${Math.round(done / 1e6)} of ${Math.round(all / 1e6)} MB`);
    }
    await finish();
}

// What the page's address asks for: ?join=CODE, a game of somebody's, and ?argument=, whatever the program takes
function wishes(): string[] {
    const query = new URLSearchParams(location.search);
    const code = query.get("join") ?? "";
    return [...(/^[a-z0-9]{10}$/.test(code) ? ["--join", code] : []), ...query.getAll("argument")];
}

async function play(): Promise<void> {
    at("ready", HTMLElement).hidden = true;
    tell("Loading …");
    const canvas = at("canvas", HTMLCanvasElement);
    canvas.addEventListener("contextmenu", (event) => event.preventDefault());
    // keys that a browser has uses for, but none that makes a letter: those would be lost
    window.addEventListener("keydown", (event) => {
        if (/^(F([1-9]|10)|Tab|Backspace|Alt|Arrow.*|Page.*|Home|End)$/.test(event.key))
            event.preventDefault();
    }, { capture: true });
    canvas.style.display = "block";
    await startTerranDomain({
        canvas,
        arguments: wishes(),
        print: (text) => console.log(text),
        printErr: (text) => console.warn(text),
        setStatus: (text) => { if (text) tell(text); },
        ended: () => location.reload(),
        onAbort: (what) => fail("The game has stopped: " + what),
    });
    at("menu", HTMLElement).hidden = true;
    canvas.focus();
}

async function start(): Promise<void> {
    if (!("serviceWorker" in navigator) || !("storage" in navigator) || !("getDirectory" in navigator.storage))
        throw new Error("This browser can't run the game, or the page isn't served by https.");
    if (!crossOriginIsolated) {
        await navigator.serviceWorker.register("headers.js");
        await navigator.serviceWorker.ready;
        if (sessionStorage.getItem("reloaded"))
            throw new Error("This browser doesn't give the page threads. A private window may be why.");
        sessionStorage.setItem("reloaded", "1");
        location.reload();
        return;
    }
    sessionStorage.removeItem("reloaded");
    await new Promise<void>((resolve, reject) => {
        const script = document.createElement("script");
        script.src = "terrandomain.js";
        script.onload = () => resolve();
        script.onerror = () => reject(new Error("terrandomain.js can't be loaded."));
        document.head.append(script);
    });
    at("folder", HTMLElement).onclick = () => at("files", HTMLInputElement).click();
    at("files", HTMLInputElement).onchange = () => { copy([...(at("files", HTMLInputElement).files ?? [])]).then(show).catch(async (error) => { await show(); fail(error); }); };
    at("installer", HTMLElement).onclick = () => at("setup", HTMLInputElement).click();
    at("setup", HTMLInputElement).onchange = () => {
        const chosen = at("setup", HTMLInputElement).files?.[0];
        at("setup", HTMLInputElement).value = "";           // the same one may be chosen again
        if (chosen)
            unpack(chosen).catch(async (error) => { await show(); fail(error); });
    };
    at("play", HTMLElement).onclick = () => { play().catch(fail); };
    at("remove", HTMLElement).onclick = async () => {
        const place = await folder();
        await place.removeEntry(kDone);
        await place.removeEntry("game", { recursive: true });
        await show();
    };
    await show();
}

start().catch(fail);
