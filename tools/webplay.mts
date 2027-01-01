// Plays the page of the port (docs/PORT.md, "For browsers") in a hidden browser, as somebody would: by the mouse and the
// keys, with the player's files chosen in the page. Its server sends plain files without any headers of its own, as
// GitHub Pages does.
//   node tools/webplay.mts SCRIPT OUT [--keep] [--at URL] [--size WxH]
// SCRIPT has lines as port/picture/Window.h's: menu (waits for the first frames), wait MS, move X Y, click X Y, key NAME, type TEXT, picture FILE, speed MS,
// quit; sound MS, how loud it gets; and stacks, what
// each thread does; size W H, another size for the page. All in the page's pixels, 1024x768 without --size. The pictures and the page's words go to the folder OUT. --keep: the
// browser's profile stays there, with the game's files in it, and is used again.
// --at: the page at this address, such as the published one, and not the one built here. With ?argument=--no-films no film
// takes the first clicks.
// $TD_GAME: the folder to choose, or GOG's installer, and not orig/ee.
// Needs chromium ($CHROMIUM or in the path).
import { spawn } from "node:child_process";
import { createServer } from "node:http";
import type { AddressInfo } from "node:net";
import { existsSync, readFileSync, rmSync, statSync, writeFileSync, mkdirSync } from "node:fs";
import { extname, join, resolve } from "node:path";

const kRoot = resolve(import.meta.dirname, "..");
const kSite = join(kRoot, "build/port/web/site");
const kKinds: Record<string, string> = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".data": "application/octet-stream" };
const [script, out] = process.argv.slice(2);
if (script === undefined || out === undefined)
    throw new Error("webplay.mts SCRIPT OUT [--keep] [--at URL]");
const keeps = process.argv.includes("--keep");
const elsewhere = process.argv.includes("--at") ? process.argv[process.argv.indexOf("--at") + 1] : undefined;
if (process.argv.includes("--at") && elsewhere === undefined)
    throw new Error("--at URL");
const size = process.argv.includes("--size") ? process.argv[process.argv.indexOf("--size") + 1] ?? "" : "1024x768";
if (!/^\d+x\d+$/.test(size))
    throw new Error("--size WxH");
const kKeptPort = 48317;
const kFolder = "/TerranDomain/";         // not at the top, as on GitHub Pages
const sleep = (time: number): Promise<void> => new Promise((done) => setTimeout(done, time));

mkdirSync(out, { recursive: true });
const server = createServer((request, answer) => {
    const path = new URL(request.url ?? "/", "http://x").pathname;
    const name = path.startsWith(kFolder) ? path.slice(kFolder.length).replace(/^$/, "index.html") : "";
    const file = join(kSite, name);
    if (!name || !file.startsWith(kSite) || !existsSync(file)) {
        answer.writeHead(404).end();
        return;
    }
    answer.writeHead(200, { "Content-Type": kKinds[extname(file)] ?? "text/plain" }).end(readFileSync(file));
});
// the browser keeps files by the page's address, port included, so a kept profile needs the same one again
await new Promise<void>((done, fail) => server.once("error", fail).listen(keeps ? kKeptPort : 0, "127.0.0.1", done));
const port = (server.address() as AddressInfo).port;

const profile = resolve(out, "profile");
if (!keeps)
    rmSync(profile, { recursive: true, force: true });
const browser = spawn(process.env.CHROMIUM ?? "chromium", ["--headless=new", "--remote-debugging-port=0", `--user-data-dir=${profile}`,
    "--no-first-run", "--mute-audio", "--window-size=1024,768", "--hide-scrollbars", "--enable-gpu", "--ignore-gpu-blocklist",
    "--use-angle=gl-egl", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
for (const signal of ["SIGTERM", "SIGINT"] as const)         // it isn't left running, holding the profile
    process.once(signal, () => {
        browser.kill();
        process.exit(1);
    });
const words: string[] = [];

// what of the browser's answers and events is looked at
type Shown = { value?: unknown; description?: string };
type Answer = { targetId: string; sessionId: string; root: { nodeId: number }; nodeId: number; data: string; result: Shown };
type Event = { args: Shown[]; exceptionDetails: { text: string; exception?: Shown }; entry: { level: string; text: string };
               targetInfo: { type: string }; sessionId: string; callFrames: { functionName: string }[] };
type Message = { id?: number; error?: { message: string }; result: Answer; method?: string; params: Event; sessionId?: string };
let code = 0;
try {
    const address = await new Promise<string>((done, fail) => {
        let said = "";
        browser.stderr.on("data", (data: Buffer) => {
            said += data;
            const found = /DevTools listening on (\S+)/.exec(said);
            if (found?.[1])
                done(found[1]);
        });
        browser.on("exit", () => fail(new Error("the browser ended: " + said.slice(-500))));
    });
    const socket = new WebSocket(address);
    await new Promise((done) => socket.addEventListener("open", done));
    const waiting = new Map<number, { done: (answer: Answer) => void; fail: (error: Error) => void }>();
    let number = 0;
    let session: string | undefined;
    const workers = new Map<string, string>();             // the threads' sessions, with where each was last
    const send = (method: string, params: object = {}, sessionId = session): Promise<Answer> => new Promise((done, fail) => {
        waiting.set(++number, { done, fail });
        socket.send(JSON.stringify({ id: number, method, params, sessionId }));
    });
    const say = (text: string): void => { words.push(text); };
    socket.addEventListener("message", ({ data }) => {
        const message = JSON.parse(String(data)) as Message;
        if (message.id) {
            const asked = waiting.get(message.id);
            waiting.delete(message.id);
            if (message.error)
                asked?.fail(new Error(message.error.message));
            else
                asked?.done(message.result);
        } else if (message.method === "Target.attachedToTarget" && message.params.targetInfo.type === "worker")
            workers.set(message.params.sessionId, "");
        else if (message.method === "Debugger.paused" && message.sessionId !== undefined) {
            workers.set(message.sessionId, message.params.callFrames.map((frame) => frame.functionName).join(" < "));
            void send("Debugger.resume", {}, message.sessionId);
        } else if (message.method === "Runtime.consoleAPICalled")
            say(message.params.args.map((arg) => String(arg.value ?? arg.description)).join(" "));
        else if (message.method === "Runtime.exceptionThrown")
            say("exception: " + (message.params.exceptionDetails.exception?.description ?? message.params.exceptionDetails.text));
        else if (message.method === "Log.entryAdded")
            say(`${message.params.entry.level}: ${message.params.entry.text}`);
    });
    const { targetId } = await send("Target.createTarget", { url: "about:blank" });
    ({ sessionId: session } = await send("Target.attachToTarget", { targetId, flatten: true }));
    for (const what of ["Runtime", "Page", "Log", "DOM"])
        await send(what + ".enable");
    await send("Target.setAutoAttach", { autoAttach: true, waitForDebuggerOnStart: false, flatten: true });
    await send("Emulation.setDeviceMetricsOverride", { width: 1024, height: 768, deviceScaleFactor: 1, mobile: false });
    const ask = async (expression: string): Promise<unknown> => {
        const answer = await send("Runtime.evaluate", { expression, awaitPromise: true, returnByValue: true, userGesture: true });
        return answer.result.value;
    };
    const until = async (expression: string, what: string, time = 60000): Promise<void> => {
        for (const end = Date.now() + time; Date.now() < end; await sleep(200))
            if (await ask(expression).catch(() => false))
                return;
        throw new Error(`${what}: ${await ask("document.getElementById('state')?.textContent + ' ' + document.getElementById('problem')?.textContent")}`);
    };
    const shown = (id: string): string => `!document.getElementById("${id}").hidden`;
    const resize = (width: number, height: number): Promise<Answer> =>
        send("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: false });
    const [width = 0, height = 0] = size.split("x").map(Number);
    await resize(width, height);
    await send("Page.navigate", { url: elsewhere ?? `http://127.0.0.1:${port}${kFolder}${process.env.TD_QUERY ?? ""}` });
    await until(`crossOriginIsolated && (${shown("choose")} || ${shown("ready")})`, "the page has no threads or no menu");
    if (await ask(shown("choose"))) {
        const { root } = await send("DOM.getDocument");
        const game = resolve(process.env.TD_GAME ?? join(kRoot, "orig/ee"));
        const selector = statSync(game).isFile() ? "#setup" : "#files";
        const { nodeId } = await send("DOM.querySelector", { nodeId: root.nodeId, selector });
        const before = Date.now();
        await send("DOM.setFileInputFiles", { nodeId, files: [game] });
        await until(`crossOriginIsolated && ${shown("ready")}`, "the files aren't there", 120000);
        say(`the game's files are there after ${((Date.now() - before) / 1000).toFixed(1)} s`);
    }
    // the game copies its picture to the canvas once a frame
    await ask(`{ const real = WebGL2RenderingContext.prototype.blitFramebuffer; globalThis.framesShown = 0;
        WebGL2RenderingContext.prototype.blitFramebuffer = function (...all) { framesShown++; return real.apply(this, all); }; }`);
    // and its sound to a node of the page's, whose output is looked at
    await ask(`{ const real = AudioNode.prototype.connect; globalThis.loudest = 0;
        AudioNode.prototype.connect = function (to, ...all) {
            if (to === this.context.destination) {
                const look = this.context.createAnalyser(), data = new Float32Array(look.fftSize);
                setInterval(() => { look.getFloatTimeDomainData(data); for (const one of data) loudest = Math.max(loudest, Math.abs(one)); }, 40);
                real.call(this, look);
            }
            return real.call(this, to, ...all); }; }`);
    const started = Date.now();
    await ask("document.getElementById('play').click()");
    await until("document.getElementById('menu').hidden", "the game doesn't start");

    const mouse = (type: string, x: number, y: number, more: object = {}): Promise<Answer> => send("Input.dispatchMouseEvent", { type, x, y, ...more });
    for (const line of readFileSync(script, "utf8").split("\n")) {
        const [what, ...rest] = line.split(" ");
        const [x = 0, y = 0] = rest.map(Number);
        const name = rest[0] ?? "";
        if (what === "wait")
            await sleep(x);
        else if (what === "size")
            await resize(x, y);
        else if (what === "move" || what === "click") {
            await mouse("mouseMoved", x, y);
            await sleep(200);
            if (what === "click") {
                await mouse("mousePressed", x, y, { button: "left", clickCount: 1 });
                await sleep(100);
                await mouse("mouseReleased", x, y, { button: "left", clickCount: 1 });
                await sleep(200);
            }
        } else if (what === "key") {
            const codes: Record<string, number> = { Escape: 27, Return: 13, F10: 121 };
            const key = { key: name === "Return" ? "Enter" : name, code: name === "Return" ? "Enter" : name,
                          windowsVirtualKeyCode: codes[name] ?? 0 };
            await send("Input.dispatchKeyEvent", { type: "rawKeyDown", ...key });
            await sleep(100);
            await send("Input.dispatchKeyEvent", { type: "keyUp", ...key });
            await sleep(100);
        } else if (what === "type") {
            for (const text of rest.join(" "))
                await send("Input.dispatchKeyEvent", { type: "char", text, key: text });
        } else if (what === "picture")
            writeFileSync(join(out, name.replace(/\.ppm$/, ".png")),
                          Buffer.from((await send("Page.captureScreenshot", { format: "png" })).data, "base64"));
        else if (what === "speed")
            say(`frames a second: ${await ask(`new Promise((done) => { const before = framesShown; setTimeout(() => done(
                Math.round((framesShown - before) * 1000 / ${x})), ${x}); })`)}`);
        else if (what === "menu") {
            await until("framesShown > 30", "no frame is drawn", 60000);
            say(`the menu is there after ${((Date.now() - started) / 1000).toFixed(1)} s`);
        } else if (what === "stacks") {
            for (const worker of workers.keys()) {
                void send("Debugger.enable", {}, worker).catch(() => undefined);
                void send("Debugger.pause", {}, worker).catch(() => undefined);
            }
            await sleep(3000);
            for (const stack of workers.values())
                say("thread: " + (stack || "(waits)"));
        } else if (what === "sound")

            say(`the loudest sample: ${await ask(`new Promise((done) => { loudest = 0; setTimeout(() => done(loudest.toFixed(3)), ${x}); })`)}`);
        else if (what === "quit")
            break;
    }
} catch (error) {
    words.push("webplay: " + (error instanceof Error ? error.message : String(error)));
    code = 1;
} finally {
    writeFileSync(join(out, "page.log"), words.join("\n") + "\n");
    console.log(words.slice(-40).join("\n"));
    browser.removeAllListeners("exit");
    const ended = new Promise((done) => browser.on("exit", done));
    browser.kill();
    await ended;
    server.close();
    if (!keeps)
        rmSync(profile, { recursive: true, force: true });
}
process.exit(code);
