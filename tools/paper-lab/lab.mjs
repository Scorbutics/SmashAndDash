#!/usr/bin/env node
// tools/paper-lab : the look of the world on paper and of the edge of the painting, tried on a picture of the game taken without its
// paper (a run with --env SAD_PAPER=0, Interface.hideInterface(true), ska-console shot), in headless Chromium (WebGL, GLSL ES 1.00 :
// lab.html), before the shader of the game (src/shaders/paper.frag) is changed.
//   node tools/paper-lab/lab.mjs <raw.png> <out.png> [--option key=value ...]
//   options : style 0 1 2 (the edge : vignette, torn, frame ; 3 : a crossing, crossWidth crossY crossHalf ; 4 : drawn from --mask <png> : red the
//   bare paper, green a sketch), edgeX, edgeAngle (radians), paintX, paintY, paintR (pixels), block (48)
// Needs the modules of tools/render3d (npm install --prefix tools/render3d).
import fs from "node:fs";
import path from "node:path";
import { createRequire } from "node:module";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const require = createRequire(path.join(here, "..", "render3d", "package.json"));
const { chromium } = require("playwright");
process.env.TMPDIR = path.join(here, "..", "..", "build", "tmp");
fs.mkdirSync(process.env.TMPDIR, { recursive: true });

const [input, output, ...rest] = process.argv.slice(2);
if (!input || !output) {
	console.error("usage : lab.mjs <raw.png> <out.png> [--option key=value]");
	process.exit(2);
}
const options = { style: 0, edgeX: 760, edgeAngle: 0.25, paintX: 556, paintY: 310, paintR: 420, block: 48, worldX: 487000, worldY: 474800 };
let maskPath = null;
for (let i = 0; i < rest.length; i++) {
	if (rest[i] === "--mask") {
		maskPath = rest[++i];
	} else if (rest[i] === "--option") {
		const [k, v] = rest[++i].split("=");
		options[k] = Number(v);
	}
}
const browser = await chromium.launch({ headless: true, args: ["--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"] });
try {
	const page = await browser.newPage();
	page.on("pageerror", (error) => console.error(`page : ${error.message}`));
	await page.goto("file://" + path.join(here, "lab.html"));
	await page.waitForFunction(() => window.ready === true);
	const image = "data:image/png;base64," + fs.readFileSync(input).toString("base64");
	// (Style 4 : the picture of its mask, --mask <png>)
	const mask = maskPath ? "data:image/png;base64," + fs.readFileSync(maskPath).toString("base64") : null;
	const data = await page.evaluate(([i, o, m]) => window.render(i, o, m), [image, options, mask]);
	fs.writeFileSync(output, Buffer.from(data.split(",")[1], "base64"));
	console.log(output);
} finally {
	await browser.close();
}
