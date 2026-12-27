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
        for (let i = 0; i < count; i++) {
            const length = read(pos, 2).readUInt16LE();
            const name = read(pos + 2, length).toString().toLowerCase().replaceAll("\\", "/");
            pos += length + 2;
            if (!["interface/dialoguemenu.swf", "interface/fonts_en.swf"].includes(name)) continue;
            const start = Number(entries.readBigUInt64LE(i * 36 + 16));
            const packed = entries.readUInt32LE(i * 36 + 24);
            const size = entries.readUInt32LE(i * 36 + 28);
            const data = read(start, packed || size);
            const movie = packed ? require("node:zlib").inflateSync(data) : data;
            assert.equal(movie.length, size);
            movies.set(name.endsWith("dialoguemenu.swf") ? "stock.swf" : "fonts_en.swf", movie);
        }
        assert.equal(movies.size, 2);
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
        let y;
        page.on("pageerror", error => errors.push(String(error)));
        page.on("console", msg => {
            const text = msg.text();
            if (process.env.DEBUG_MOVIE && /error|exception/i.test(text)) console.log(text.slice(0,800));
            if (process.env.DEBUG_MOVIE && text.includes("log_adapter")) console.log(text.split("color: ")[0].slice(0,280));
            if (text.includes("%cERROR") || text.includes("Failed:")) errors.push(text);
            const target = text.match(/target (\d+)/);
            if (target) y = Number(target[1]);
            const match = text.match(/choice [0-3]|fixture passed|click passed|case change \d+/);
            if (match) events.push(match[0]);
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
            if (movies.has(file)) return route.fulfill({body: movies.get(file), contentType: "application/x-shockwave-flash"});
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
        for (let i = 0; i < 160 && !errors.length && !events.includes("fixture passed"); ++i)
            await page.waitForTimeout(100);
        const screenshot = () => page.screenshot({path: path.join(build, "menu.png"), clip: {x:165,y:365,width:950,height:270}});
        await screenshot();
        assert.deepEqual(errors, []);
        assert.deepEqual(events, ["choice 0", "choice 1", "choice 2", "choice 3", "fixture passed"]);
        assert.ok(y > 0 && y < 720);
        await page.mouse.click(1224, 22); // dismiss software-renderer overlay if present
        for (const [i, x] of [480, 1200, 480].entries()) {
            await page.mouse.move(x, y);
            for (let n = 0; n < 60 && !errors.length && events.length <= 5+i; ++n)
                await page.waitForTimeout(50);
            assert.deepEqual(errors, []);
            assert.equal(events[5+i], "case change " + (i+1));
        }
        await page.waitForTimeout(150);
        const panel = await screenshot();
        // Sample both edges, key column and clear right margin on every row.
        // Exclude the antialiased perimeter and use an interior reference.
        const continuous = await page.evaluate(async bytes => {
            const bitmap = await createImageBitmap(new Blob([bytes], {type: "image/png"}));
            const ctx = new OffscreenCanvas(bitmap.width, bitmap.height).getContext("2d");
            ctx.drawImage(bitmap, 0, 0);
            const pixel = (x, y) => ctx.getImageData(x, y, 1, 1).data.slice(0, 3).join(",");
            const outside = pixel(1, 1);
            for (const x of [17, 23, 60, 892, 896]) {
                const color = pixel(x, 100);
                if (color === outside) return false;
                for (let y = 91; y <= 246; ++y) {
                    if (pixel(x, y) !== color || pixel(14, y) !== outside ||
                        pixel(900, y) !== outside) return false;
                }
            }
            return true;
        }, new Uint8Array(panel));
        assert.ok(continuous, "uniform panel edges and no holes between rows");
        await page.mouse.click(480, y);
        for (let i = 0; i < 50 && !errors.length && !events.includes("click passed"); ++i)
            await page.waitForTimeout(100);
        assert.deepEqual(events.slice(8), ["choice 2", "click passed"]);
        assert.deepEqual(errors, []);
        console.log("Menu callbacks, layout, keyboard/controller, hover case and mouse routing passed.");
    } finally {
        await browser.close();
    }
}
test().catch(err => { console.error(err); process.exitCode = 1; });
