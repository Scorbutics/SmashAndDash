#version 450
// The world as a watercolour on paper (PaperLook, Renderer::setWorldShader : the world only, the interface over it is
// not) : the grain of the paper fixed to the screen (the sheet under the paint), the pigment that pools where the
// colours change (it also softens the edges of the pixel art), a warm wash, a soft vignette. Subtle : the painted tiles
// already carry their own wash (tools/render3d).
layout(location = 0) in vec4 v_color;
layout(location = 1) in vec2 v_uv;
layout(location = 0) out vec4 o_color;
layout(set = 2, binding = 0) uniform sampler2D u_texture;
layout(set = 3, binding = 0) uniform Uniforms {
	// x : grain, y : pooling at the edges, z : warm wash, w : vignette (0 .. 1 each)
	vec4 u_paper;
	// x, y : size of the screen (pixels), z : the seed of the paper, w : what is vivid keeps its colours in the storm (0 .. 1)
	vec4 u_screen;
	// x, y : where the world seen starts (pixels of the world)
	// z : the light of a strike (0 .. 1)
	vec4 u_world;
	// The storm : x : how thick its fog is (0 : none), y, z : where the player is on the screen, w : how far is seen (pixels of the world)
	vec4 u_storm;
};

float hash(vec2 p) {
	return fract(sin(dot(p, vec2(127.1, 311.7)) + u_screen.z) * 43758.5453);
}

float noise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	vec2 u = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), u.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), u.x), u.y);
}

// (For the storm : no sine, its lattice stays small : no seam far in the world)
float mist(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	vec2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
	vec4 x = mod(vec4(i.x, i.x + 1.0, i.x, i.x + 1.0), 251.0);
	vec4 y = mod(vec4(i.y, i.y, i.y + 1.0, i.y + 1.0), 241.0);
	vec4 h = fract((x * 0.1031 + 0.17) * (y * 0.1137 + 0.31) * 7.13 + x * 0.3719 + y * 0.7193);
	h = fract(h * (h + 19.19) * 3.7);
	return mix(mix(h.x, h.y, u.x), mix(h.z, h.w, u.x), u.y);
}

// The paint of the alpha of the world (a sketch 0 .. 1 painted)
// (From 0.40 to 0.48 : faded, a place with no season of its own, a crossing of the borders : as painted, its colours washed out)
float paint(float a) {
	return a < 0.48 ? 1.0 : clamp((a - 0.5) * 2.0, 0.0, 1.0);
}

float fbm(vec2 p) {
	return noise(p) * 0.5 + noise(p * 2.03 + 1.7) * 0.27 + noise(p * 4.1 + 5.3) * 0.15 + noise(p * 8.3 + 2.1) * 0.08;
}

void main() {
	vec2 texel = 1.0 / vec2(textureSize(u_texture, 0));
	vec4 color = texture(u_texture, v_uv);
	vec3 rgb = color.rgb;
	vec3 right = texture(u_texture, v_uv + vec2(1.5, 0.0) * texel).rgb;
	vec3 below = texture(u_texture, v_uv + vec2(0.0, 1.5) * texel).rgb;
	vec3 left = texture(u_texture, v_uv - vec2(1.5, 0.0) * texel).rgb;
	vec3 above = texture(u_texture, v_uv - vec2(0.0, 1.5) * texel).rgb;

	// The pigment pools where the colours change : darker along the edges (4 neighbours, a pixel and a half away)
	vec3 around = right + left + below + above;
	float edge = clamp(length(rgb - around * 0.25) * 1.8, 0.0, 1.0);
	rgb *= 1.0 - 0.14 * edge * u_paper.y;

	// The alpha of the world (PaperLook::Mask) : from 0.5 a sketch to 1 painted ; below 0.4 the bare paper (World/Borders : the edge of
	// the painting), from 0 at its edge to 0.3 as far in as it is said
	// What is not painted yet : an ink sketch on parchment, its edge soaks like wet paint, fixed to the world
	// (Its steps smoothed, from what is not paper around)
	vec2 far = 9.0 * texel;
	float a1 = texture(u_texture, v_uv + vec2(far.x, 0.0)).a, a2 = texture(u_texture, v_uv - vec2(far.x, 0.0)).a;
	float a3 = texture(u_texture, v_uv + vec2(0.0, far.y)).a, a4 = texture(u_texture, v_uv - vec2(0.0, far.y)).a;
	vec4 taps = vec4(a1, a2, a3, a4);
	vec4 onWorld = step(0.4, taps);
	float centre = step(0.4, color.a);
	float shares = 2.0 * centre + dot(onWorld, vec4(1.0));
	vec4 fadedTaps = onWorld * (1.0 - step(0.48, taps));
	vec4 paintedTaps = max(clamp((taps - 0.5) * 2.0, 0.0, 1.0), fadedTaps);
	float mask = shares > 0.0 ? (2.0 * centre * paint(color.a) + dot(onWorld, paintedTaps)) / shares : 1.0;
	float faded = (2.0 * centre * (1.0 - step(0.48, color.a)) + dot(fadedTaps, vec4(1.0))) / 6.0;
	vec2 w = v_uv * vec2(textureSize(u_texture, 0)) + u_world.xy;
	if (mask < 0.998) {
		// (Turned and bent : the lattice of the noise does not show)
		vec2 t = mat2(0.80, 0.60, -0.60, 0.80) * w;
		t += 16.0 * vec2(noise(w / 41.0 + 3.7) - 0.5, noise(w / 37.0 + 11.3) - 0.5);
		float soak = noise(t / 31.0) * 0.5 + noise(t.yx / 17.0 + 5.1) * 0.3 + noise(t / 7.0) * 0.2;
		float wet = mask + (soak - 0.5) * 2.2 * mask * (1.0 - mask);
		float painted = smoothstep(0.38, 0.62, wet);
		vec3 toLight = vec3(0.3, 0.59, 0.11);
		float light = dot(color.rgb, toLight);
		float gx = dot(right - left, toLight);
		float gy = dot(below - above, toLight);
		// The lines of the drawing, its dark parts washed, the hatches of its shadows
		float line = smoothstep(0.10, 0.34, sqrt(gx * gx + gy * gy));
		line = max(line, 0.85 * smoothstep(0.26, 0.12, light));
		float hatch = step(0.72, fract((w.x + w.y) / 9.0 + 0.15 * soak)) * smoothstep(0.5, 0.3, light) * 0.35;
		vec3 sheet = vec3(0.925, 0.872, 0.760) * (0.97 + 0.06 * soak);
		vec3 sketch = sheet * mix(0.80, 1.0, smoothstep(0.15, 0.75, light));
		sketch = mix(sketch, vec3(0.20, 0.17, 0.14), clamp(max(line * 0.8, hatch), 0.0, 1.0));
		// The wash gathers at the edge of the paint
		float rim = painted * (1.0 - painted) * 4.0;
		rgb = mix(sketch, rgb, painted) * (1.0 - 0.18 * rim);
	}

	// Faded (a crossing of the borders with no season yet) : its colours washed out towards the paper, a grey wash
	{
		// (Wider : 4 more taps, 22 pixels away ; its edge soft and uneven, as a wash)
		float wide = 0.0;
		for (int k = 0; k < 4; k++) {
			vec2 d = vec2(cos(float(k) * 1.5708 + 0.785), sin(float(k) * 1.5708 + 0.785));
			float a = texture(u_texture, v_uv + d * 22.0 * texel).a;
			wide += step(0.4, a) * (1.0 - step(0.48, a));
		}
		faded = (faded * 6.0 + wide * 1.5) / 12.0;
		faded = smoothstep(0.25, 0.75, faded + (noise(w / 23.0) - 0.5) * 0.35 + (noise(w / 7.0) - 0.5) * 0.12);
	}
	if (faded > 0.0) {
		vec3 grey = vec3(dot(rgb, vec3(0.3, 0.59, 0.11)));
		vec3 washed = mix(mix(rgb, grey, 0.8), vec3(0.95, 0.93, 0.88), 0.38) * (0.97 + 0.06 * noise(w / 40.0));
		rgb = mix(rgb, washed, faded);
	}

	// The edge of the painting (World/Borders) : the sheet of the world torn, a white fibrous lip, its soft shadow on the bare paper
	// below, a pencil grid on it (the blocks, as a painter squares a sheet up) fading away from the edge. Where it is near : the
	// share of paper around (two rings, 12 and 24 pixels) places the tear
	// (The edge comes in squares of 12 pixels : two rings round them off)
	float nearPaper = 1.0 - centre * step(0.4, texture(u_texture, v_uv + vec2(26.0, 0.0) * texel).a) * step(0.4, texture(u_texture, v_uv - vec2(26.0, 0.0) * texel).a)
		* step(0.4, texture(u_texture, v_uv + vec2(0.0, 26.0) * texel).a) * step(0.4, texture(u_texture, v_uv - vec2(0.0, 26.0) * texel).a);
	if (nearPaper > 0.0) {
		float blank = 2.0 * (1.0 - centre);
		for (int k = 0; k < 8; k++) {
			float angle = float(k) * 0.785398 + 0.39;
			vec2 d = vec2(cos(angle), sin(angle));
			blank += 1.0 - step(0.4, texture(u_texture, v_uv + d * 8.0 * texel).a);
			blank += 1.0 - step(0.4, texture(u_texture, v_uv + d * 16.0 * texel).a);
			blank += 1.0 - step(0.4, texture(u_texture, v_uv + d.yx * 24.0 * texel).a);
		}
		blank /= 26.0;
		float tear = (blank - 0.5) * 44.0 + 12.0 * (fbm(w / 13.0) - 0.5) + 4.0 * (noise(w / 3.0) - 0.5);
		float present = step(tear, 0.0);
		float lip = smoothstep(-11.0 - 6.0 * noise(w / 17.0), -1.5, tear) * present;
		vec3 core = vec3(0.99, 0.985, 0.965) * (0.97 + 0.03 * noise(w / 4.0));
		float grain = fbm(w / 3.0);
		float fibres = smoothstep(0.62, 0.7, noise(vec2(w.x / 2.0, w.y / 38.0) + noise(w / 90.0) * 6.0)) * 0.5;
		vec3 bare = vec3(0.972, 0.952, 0.905) * (0.965 + 0.06 * grain) - 0.025 * fibres;
		vec2 cell = abs(fract(w / 48.0 + 0.5) - 0.5) * 48.0;
		float grid = smoothstep(1.3, 0.2, min(cell.x, cell.y) + (noise(w / 23.0) - 0.5) * 1.2) * (0.55 + 0.45 * noise(w / 11.0));
		// (How far in : the alpha of the paper, 0 at its edge)
		float gridFade = 1.0 - smoothstep(0.0, 0.3, (1.0 - centre) * color.a);
		float shadow = smoothstep(16.0, -4.0, tear) * (1.0 - present);
		vec3 sheet = mix(rgb, core, lip);
		rgb = mix(bare * (1.0 - 0.30 * shadow), sheet, present);
		rgb = mix(rgb, vec3(0.40, 0.40, 0.45), 0.18 * grid * gridFade * (1.0 - present) * (1.0 - shadow));
	}

	// The storm (World/Storm) : the colours fade, beyond what is seen all is ink ; a strike lights it for a moment
	if (u_storm.x > 0.0) {
		vec2 s = v_uv * vec2(textureSize(u_texture, 0));
		// (Turned and bent, as the sketch)
		vec2 b = mat2(0.80, 0.60, -0.60, 0.80) * (s + u_world.xy);
		b += 30.0 * vec2(mist(b / 71.0 + 2.3) - 0.5, mist(b.yx / 63.0 + 9.1) - 0.5);
		float billow = mist(b / 57.0) * 0.5 + mist(mat2(0.6, -0.8, 0.8, 0.6) * b / 29.0) * 0.3 + mist(b.yx / 11.0) * 0.2;
		float far = length((s - u_storm.yz) * vec2(1.0, 1.15)) / max(u_storm.w, 1.0) + (billow - 0.5) * 0.45;
		float fog = smoothstep(0.7, 1.25, far) * u_storm.x * (1.0 - 0.8 * u_world.z);
		float grey = dot(rgb, vec3(0.3, 0.59, 0.11));
		// (On the roof of a tower what is vivid stays so : u_screen.w)
		float vivid = smoothstep(0.28, 0.55, max(rgb.r, max(rgb.g, rgb.b)) - min(rgb.r, min(rgb.g, rgb.b))) * u_screen.w;
		fog *= 1.0 - 0.75 * vivid;
		rgb = mix(rgb, vec3(grey) * vec3(0.72, 0.76, 0.88), 0.55 * u_storm.x * (1.0 - 0.6 * u_world.z) * (1.0 - vivid));
		rgb = mix(rgb, vec3(0.105, 0.10, 0.135) * (0.8 + 0.4 * billow) + 0.05 * grey, 0.97 * fog);
		rgb += vec3(0.10, 0.11, 0.14) * u_world.z * u_storm.x;
	}

	// The paper : its fine grain, its fibres, an uneven wash, fixed to the screen
	vec2 p = gl_FragCoord.xy;
	float grain = noise(p / 1.6) * 0.55 + noise(p / 6.0) * 0.45;
	float wash = noise(p / 150.0);
	rgb *= 1.0 + (grain - 0.5) * 0.07 * u_paper.x + (wash - 0.5) * 0.05 * u_paper.x;

	// A warm wash : the colours drift a little towards the paper, the shadows lifted
	vec3 paper = vec3(1.0, 0.975, 0.91);
	rgb = mix(rgb, paper, 0.04 * u_paper.z);
	rgb = mix(rgb, rgb * paper, 0.25 * u_paper.z);

	// A soft vignette
	vec2 fromCenter = gl_FragCoord.xy / u_screen.xy - 0.5;
	rgb *= mix(1.0, smoothstep(0.95, 0.3, length(fromCenter)), 0.22 * u_paper.w);

	o_color = vec4(rgb * v_color.rgb, 1.0);
}
