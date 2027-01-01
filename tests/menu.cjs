// Exercise the plugin's layout against the installed stock menu in memory.
// All requests are intercepted and served from local files.
const { chromium } = require("../build/node_modules/playwright-core");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const build = path.resolve(__dirname, "../build");

function stockMovies() {
    assert.ok(process.env.DATA, "Pass DATA=/path/to/Fallout 4/Data");
    const fd = fs.openSync(path.join(process.env.DATA, "Fallout4 - Interface.ba2"), "r");
    function read(pos, length) {
        const result = Buffer.alloc(length);
        assert.equal(fs.readSync(fd, result, 0, length, pos), length);
        return result;
    }
    try {
        const header = read(0, 24);
        assert.equal(header.toString("ascii", 0, 4), "BTDX");
        assert.equal(header.toString("ascii", 8, 12), "GNRL");
        const count = header.readUInt32LE(12);
        const entries = read(24, count * 36);
        let pos = Number(header.readBigUInt64LE(16));
        const movies = new Map();
        const names = new Map([
            ["interface/dialoguemenu.swf", "stock.swf"],
            ["interface/fonts_en.swf", "fonts_en.swf"],
            ["interface/hudmenu.swf", "HUDMenu.swf"],
            ["interface/workshop_caravanmenu.swf", "Workshop_CaravanMenu.swf"]
        ]);
        for (let i = 0; i < count; i++) {
            const length = read(pos, 2).readUInt16LE();
            const name = read(pos + 2, length).toString().toLowerCase().replaceAll("\\", "/");
            pos += length + 2;
            if (name.startsWith("interface/components/conditionclips/")) names.set(name, path.basename(name));
            if (!names.has(name)) continue;
            const start = Number(entries.readBigUInt64LE(i * 36 + 16));
            const packed = entries.readUInt32LE(i * 36 + 24);
            const size = entries.readUInt32LE(i * 36 + 28);
            const data = read(start, packed || size);
            const movie = packed ? require("node:zlib").inflateSync(data) : data;
            assert.equal(movie.length, size);
            movies.set(names.get(name), movie);
        }
        assert.equal(movies.size, names.size);
        return movies;
    } finally {
        fs.closeSync(fd);
    }
}

async function test() {
    const movies = stockMovies();
    const browser = await chromium.launch({
        executablePath: process.env.CHROMIUM || "/usr/bin/chromium-browser",
        headless: true,
        args: ["--enable-unsafe-swiftshader"]
    });
    try {
        const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
        const errors = [], events = [];
        let target, used, highlighted=false, confirmed=false;
        page.on("pageerror", error => errors.push(String(error)));
        page.on("console", msg => {
            const text = msg.text();
            if (process.env.DEBUG_MOVIE && /error|exception/i.test(text)) console.log(text.slice(0,800));
            if (process.env.DEBUG_MOVIE && text.includes("log_adapter")) console.log(text.split("color: ")[0].slice(0,280));
            if (text.includes("%cERROR") || text.includes("Failed:")) errors.push(text);
            const point = text.match(/target (\d+) (\d+)/);
            if (point) target = point.slice(1).map(Number);
            const usedPoint = text.match(/used (\d+) (\d+)/);
            if (usedPoint) used = usedPoint.slice(1).map(Number);
            if (text.includes("used highlighted")) highlighted=true;
            if (text.includes("confirmation (x=")) confirmed=true;
            if (text.includes("HUD passed")) events.push("passed");
        });
        await page.route("**/*", route => {
            const file = path.basename(new URL(route.request().url()).pathname);
            if (file === "index.html") {
                return route.fulfill({ contentType: "text/html", body: `
                    <style>body { margin:0 }</style>
                    <script>window.RufflePlayer = { config: {
                      autoplay: "on", logLevel: "info", unmuteOverlay: "hidden",
                      backgroundColor: "#363f37", letterbox: "off"
                    }};</script><script src="/ruffle.js"></script>` });
            }
            const swf = movies.get(file) || movies.get(file.toLowerCase());
            if (swf) return route.fulfill({body: swf, contentType: "application/x-shockwave-flash"});
            const src = file === "test.swf" ? path.join(build, file) :
                path.join(build, "node_modules/@ruffle-rs/ruffle", file);
            if (!fs.existsSync(src) || !fs.statSync(src).isFile()) return route.abort();
            return route.fulfill({ path: src, contentType: file.endsWith("wasm") ? "application/wasm" :
                file.endsWith("swf") ? "application/x-shockwave-flash" : "application/javascript" });
        });
        await page.goto("http://localhost/index.html");
        await page.evaluate(async () => {
            const player = window.RufflePlayer.newest().createPlayer();
            document.body.appendChild(player);
            player.style.width = "1280px";
            player.style.height = "720px";
            await player.ruffle().load({ url: "/test.swf" });
        });
        for (let i=0; i<100 && !errors.length && !target; ++i) await page.waitForTimeout(80);
        assert.deepEqual(errors, []);
        assert.ok(target, "native list mounted");
        assert.ok(used, "used reply mounted");
        await page.mouse.click(1224,22);
        await page.mouse.move(...used);
        for (let i=0; i<100 && !errors.length && !highlighted; ++i) await page.waitForTimeout(40);
        assert.deepEqual(errors, []);
        assert.ok(highlighted, "used reply highlighted");
        await page.screenshot({path:path.join(build,"native-used.png"),clip:{x:212,y:360,width:856,height:350}});
        await page.mouse.move(used[0]+5,used[1]);
        await page.mouse.move(...target);
        await page.waitForTimeout(170);
        await page.screenshot({path:path.join(build,"native-hud.png"),clip:{x:212,y:360,width:856,height:350}});
        await page.mouse.click(...target);
        for (let i=0; i<100 && !errors.length && !confirmed; ++i) await page.waitForTimeout(40);
        assert.deepEqual(errors, []);
        assert.ok(confirmed, "confirmation shown");
        await page.screenshot({path:path.join(build,"native-confirm.png"),clip:{x:212,y:360,width:856,height:350}});
        for (let i=0; i<100 && !errors.length && !events.length; ++i) await page.waitForTimeout(80);
        assert.deepEqual(errors, []);
        assert.deepEqual(events, ["passed"]);
        console.log("Text-only HUD, wrapping, highlight sounds, skill colours, confirmation and controller routing passed.");
    } finally {
        await browser.close();
    }
}
test().catch(err => { console.error(err); process.exitCode = 1; });
