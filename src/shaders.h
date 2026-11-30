#pragma once
// GLSL 330 shader sources, embedded so the game ships as a single executable.

// ---------------------------------------------------------------------------
// Lit surface shader: sun + shadow map, hemisphere ambient, point lights,
// rim light, exponential fog and procedural surface materials.
// ---------------------------------------------------------------------------
static const char* LIT_VS = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
uniform mat4 lightVP;
uniform int matId;
uniform float time;
out vec3 fragPos;
out vec3 fragNormal;
out vec3 localPos;
out vec2 uv;
out vec4 fragLight;
void main() {
    vec3 p = vertexPosition;
    vec4 wp = matModel * vec4(p, 1.0);
    vec3 n = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    if (matId == 19) { // lava: slow heavy swell
        float w = sin(wp.x * 0.4 + time * 0.6) * 0.08 + sin(wp.z * 0.5 - time * 0.45) * 0.06;
        p.y += w; wp.y += w;
    }
    if (matId == 8) { // water: rolling waves (water meshes use translation-only transforms)
        float w = sin(wp.x * 0.55 + time * 1.3) * 0.10 + sin(wp.z * 0.8 - time * 1.7) * 0.07
                + sin((wp.x + wp.z) * 1.9 + time * 2.6) * 0.025;
        float dx = cos(wp.x * 0.55 + time * 1.3) * 0.055 + cos((wp.x + wp.z) * 1.9 + time * 2.6) * 0.047;
        float dz = cos(wp.z * 0.8 - time * 1.7) * 0.056 + cos((wp.x + wp.z) * 1.9 + time * 2.6) * 0.047;
        n = normalize(vec3(-dx, 1.0, -dz));
        p.y += w;
        wp.y += w;
    }
    fragPos = wp.xyz;
    fragNormal = n;
    localPos = p;
    uv = vertexTexCoord;
    fragLight = lightVP * wp;
    gl_Position = mvp * vec4(p, 1.0);
}
)";

static const char* LIT_FS = R"(#version 330
in vec3 fragPos;
in vec3 fragNormal;
in vec3 localPos;
in vec2 uv;
in vec4 fragLight;
uniform vec4 colDiffuse;
uniform int matId;
uniform float emissive;
uniform vec3 partSize;
uniform float flash;
uniform vec3 viewPos;
uniform vec3 sunDir;
uniform vec3 sunColor;
uniform vec3 skyAmb;
uniform vec3 groundAmb;
uniform vec3 fogColor;
uniform float fogDensity;
uniform float time;
uniform sampler2D shadowMap;
uniform int shadowRes;
uniform int lightCount;
uniform vec4 lightPos[16];
uniform vec4 lightCol[16];
out vec4 finalColor;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float hash3(vec3 p) { return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 4; i++) { v += a * noise(p); p *= 2.03; a *= 0.5; }
    return v;
}
// Triplanar coordinates chosen by the dominant normal axis.
vec2 planar(vec3 p, vec3 n) {
    vec3 a = abs(n);
    if (a.y > a.x && a.y > a.z) return p.xz;
    if (a.x > a.z) return p.zy;
    return p.xy;
}
float shadowAt(vec3 n) {
    vec3 c = fragLight.xyz / fragLight.w;
    c = c * 0.5 + 0.5;
    if (c.x < 0.0 || c.x > 1.0 || c.y < 0.0 || c.y > 1.0 || c.z > 1.0) return 1.0;
    float bias = max(0.0025 * (1.0 - dot(n, -sunDir)), 0.0007);
    float texel = 1.0 / float(shadowRes);
    float lit = 0.0;
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++) {
            float d = texture(shadowMap, c.xy + vec2(x, y) * texel).r;
            lit += (c.z - bias > d) ? 0.0 : 1.0;
        }
    return lit / 9.0;
}

void main() {
    vec3 n = normalize(fragNormal);
    vec3 base = colDiffuse.rgb;
    float rough = 0.6, metal = 0.0, ao = 1.0;
    vec3 emit = vec3(0.0);
    vec2 pp = planar(fragPos, n);

    // Bevel / contact darkening along the edges of boxes (object space).
    if (partSize.x > 0.0) {
        vec3 d = (0.5 - abs(localPos)) * partSize;
        float e = 10.0;
        vec3 ax = abs(vec3(localPos.x * 2.0, localPos.y * 2.0, localPos.z * 2.0));
        if (ax.x < 0.999) e = min(e, d.x);
        if (ax.y < 0.999) e = min(e, d.y);
        if (ax.z < 0.999) e = min(e, d.z);
        float edge = smoothstep(0.0, 0.06, e);
        ao *= mix(0.62, 1.0, edge);
        base *= mix(1.25, 1.0, smoothstep(0.0, 0.025, e)); // thin highlight on the bevel
    }

    if (matId == 1) { // painted structural steel with rivets and grime
        float g = fbm(pp * 3.0);
        base *= 0.82 + 0.3 * g;
        vec2 r = fract(pp * vec2(2.0, 2.0)) - 0.5;
        float rivet = smoothstep(0.09, 0.05, length(r));
        base = mix(base, base * 1.35, rivet * step(0.5, abs(n.z)));
        base *= mix(1.0, 0.7, smoothstep(0.55, 0.9, fbm(pp * 1.3 + 7.0)));
        rough = 0.45; metal = 0.25;
    } else if (matId == 2) { // poured concrete with panel seams
        float g = fbm(pp * 4.0);
        base *= 0.78 + 0.35 * g;
        vec2 s = abs(fract(pp / 2.0) - 0.5);
        base *= mix(0.6, 1.0, smoothstep(0.0, 0.012, 0.5 - max(s.x, s.y)));
        rough = 0.9;
    } else if (matId == 3) { // corrugated shipping container
        float ridge = sin(fragPos.x * 25.0) * step(0.5, abs(n.z)) + sin(fragPos.z * 25.0) * step(0.5, abs(n.x));
        n = normalize(n + (abs(n.z) > 0.5 ? vec3(ridge * 0.25, 0, 0) : vec3(0, 0, ridge * 0.25)));
        float rust = smoothstep(0.62, 0.85, fbm(pp * 2.5 + 3.0));
        base = mix(base * (0.88 + 0.12 * ridge), vec3(0.35, 0.17, 0.08), rust * 0.6);
        rough = 0.55; metal = 0.3;
    } else if (matId == 4) { // steel grate catwalk
        vec2 g = fract(pp * 6.0);
        if (g.x > 0.18 && g.y > 0.18) discard;
        base *= 0.9; rough = 0.35; metal = 0.7;
    } else if (matId == 5) { // rock with moss on upward faces
        float g = fbm(pp * 1.7);
        float strata = sin(fragPos.y * 9.0 + g * 4.0) * 0.5 + 0.5;
        base *= 0.7 + 0.35 * g + 0.1 * strata;
        float moss = smoothstep(0.35, 0.8, n.y) * smoothstep(0.3, 0.6, fbm(pp * 3.0 + 1.0) + 0.25);
        base = mix(base, vec3(0.17, 0.36, 0.09) * (0.8 + 0.4 * noise(pp * 9.0)), moss);
        rough = 0.95;
    } else if (matId == 6) { // foliage
        float g = fbm(pp * 5.0 + fragPos.y);
        base *= 0.6 + 0.6 * g;
        base += vec3(0.05, 0.08, 0.0) * smoothstep(0.7, 0.9, noise(pp * 14.0));
        rough = 0.75;
    } else if (matId == 7) { // wood / vine bark
        float grain = sin((fragPos.y + fragPos.x) * 30.0 + fbm(pp * 4.0) * 6.0) * 0.5 + 0.5;
        base *= 0.75 + 0.3 * grain;
        rough = 0.85;
    } else if (matId == 8) { // water
        vec3 v = normalize(viewPos - fragPos);
        float fres = pow(1.0 - max(dot(n, v), 0.0), 4.0);
        vec3 deep = base * 0.35;
        vec3 sky = skyAmb * 1.4 + sunColor * 0.15;
        vec3 col = mix(deep, sky, 0.25 + fres * 0.7);
        vec3 h = normalize(-sunDir + v);
        col += sunColor * pow(max(dot(n, h), 0.0), 220.0) * 6.0;
        float foam = smoothstep(0.72, 0.9, fbm(fragPos.xz * 1.4 + vec2(time * 0.3, time * 0.2)));
        col += vec3(0.6) * foam * 0.25;
        for (int i = 0; i < lightCount; i++) {
            vec3 L = lightPos[i].xyz - fragPos;
            float att = clamp(1.0 - length(L) / lightPos[i].w, 0.0, 1.0);
            col += lightCol[i].rgb * lightCol[i].a * att * att * 0.4;
        }
        float dist = length(viewPos - fragPos);
        float fog = 1.0 - exp(-pow(dist * fogDensity, 1.6));
        finalColor = vec4(mix(col, fogColor, fog), 1.0);
        return;
    } else if (matId == 9) { // waterfall sheet
        float s = fbm(vec2(fragPos.x * 3.0, fragPos.y * 0.6 + time * 2.2));
        float streak = fbm(vec2(fragPos.x * 9.0, fragPos.y * 0.25 + time * 3.0));
        vec3 col = mix(base * 0.7, vec3(0.92, 0.97, 1.0), smoothstep(0.35, 0.75, s * 0.6 + streak * 0.6));
        col *= 0.75 + sunColor * 0.25;
        emit = col * 0.35;
        base = col; rough = 0.3;
    } else if (matId == 10) { // skyline facade with lit windows
        vec2 cell = floor(pp * vec2(2.2, 3.0));
        vec2 f = fract(pp * vec2(2.2, 3.0));
        float win = step(0.2, f.x) * step(f.x, 0.8) * step(0.25, f.y) * step(f.y, 0.75);
        float on = step(0.62, hash(cell + floor(fragPos.z)));
        vec3 wc = mix(vec3(1.0, 0.75, 0.4), vec3(0.5, 0.85, 1.0), hash(cell * 1.7));
        emit = wc * win * on * 1.6 * step(0.5, abs(n.z));
        base *= 0.35;
        rough = 0.4;
    } else if (matId == 13) { // yellow/black hazard stripes
        float st = step(0.5, fract((fragPos.x + fragPos.y) * 1.6));
        base = mix(vec3(0.95, 0.72, 0.05), vec3(0.04), st) * (0.85 + 0.15 * noise(pp * 12.0));
        rough = 0.6;
    } else if (matId == 17) { // conveyor belt: moving ridges; emissive carries the direction
        float dir = emissive;
        float stripes = step(0.5, fract(fragPos.x * 2.5 - time * 2.75 * dir));
        base = mix(vec3(0.07), vec3(0.16), stripes) * (abs(n.y) > 0.5 ? 1.0 : 0.6);
        emit = vec3(1.0, 0.55, 0.1) * step(0.96, fract(fragPos.x * 2.5 - time * 2.75 * dir)) * step(0.5, n.y) * 0.8;
        rough = 0.5; metal = 0.4;
    } else if (matId == 18) { // ice: pale blue, glossy, with cracks
        float g = fbm(pp * 2.5);
        float crack = smoothstep(0.03, 0.0, abs(fbm(pp * 4.0 + 3.0) - 0.5));
        base = mix(vec3(0.62, 0.8, 0.92), vec3(0.85, 0.94, 1.0), g) * (1.0 - crack * 0.35);
        vec3 v0 = normalize(viewPos - fragPos);
        emit = vec3(0.25, 0.45, 0.6) * pow(1.0 - max(dot(n, v0), 0.0), 2.0) * 0.5;
        rough = 0.12; metal = 0.1;
    } else if (matId == 19) { // lava: flowing molten rock with dark crust
        vec2 q = fragPos.xz * 0.6 + vec2(time * 0.08, time * 0.05);
        float heat = fbm(q + fbm(q * 1.7 - time * 0.1));
        float crust = smoothstep(0.55, 0.75, heat);
        vec3 molten = mix(vec3(1.0, 0.25, 0.02), vec3(1.0, 0.75, 0.2), smoothstep(0.2, 0.5, heat));
        vec3 col = mix(molten * 2.2, vec3(0.08, 0.04, 0.03), crust);
        float dist = length(viewPos - fragPos);
        float fog = 1.0 - exp(-pow(dist * fogDensity, 1.6));
        finalColor = vec4(mix(col, fogColor, fog * 0.6), 1.0);
        return;
    } else if (matId == 20) { // rock dusted with snow on upward faces
        float g = fbm(pp * 1.7);
        base *= 0.7 + 0.35 * g;
        float snow = smoothstep(0.25, 0.7, n.y) * smoothstep(0.2, 0.55, fbm(pp * 2.5 + 4.0) + 0.3);
        base = mix(base, vec3(0.92, 0.95, 1.0) * (0.9 + 0.1 * noise(pp * 12.0)), snow);
        rough = mix(0.95, 0.5, snow);
    } else if (matId == 21) { // basalt with glowing magma veins
        float g = fbm(pp * 1.9);
        base *= 0.65 + 0.35 * g;
        float vein = smoothstep(0.012, 0.0, abs(fbm(pp * 0.8 + 7.0) - 0.5)) * smoothstep(0.45, 0.7, fbm(pp * 0.5 + 2.0));
        emit = vec3(1.0, 0.35, 0.05) * vein * (0.6 + 0.4 * sin(time * 2.0 + fragPos.x)) * 1.2;
        rough = 0.9;
    } else if (matId == 12) { // pure emissive
        finalColor = vec4(base * emissive, 1.0);
        return;
    } else if (matId == 14) { // polished metal
        rough = 0.25; metal = 0.85;
        base *= 0.85 + 0.15 * noise(pp * 20.0);
    } else if (matId == 15) { // leopard rosettes
        vec2 q = fragPos.xy * 5.0 + fragPos.z * 2.0;
        vec2 i = floor(q), f = fract(q);
        float m = 1.0;
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++) {
                vec2 o = vec2(x, y);
                vec2 r = o + vec2(hash(i + o), hash(i + o + 3.1)) - f;
                m = min(m, dot(r, r));
            }
        float ring = smoothstep(0.12, 0.06, abs(m - 0.18));
        base = mix(base, vec3(0.12, 0.07, 0.03), ring * 0.85);
        rough = 0.8;
    } else if (matId == 16) { // fabric / armour weave
        base *= 0.9 + 0.1 * sin(pp.x * 80.0) * sin(pp.y * 80.0);
        rough = 0.7;
    }

    // ---- lighting ----
    vec3 v = normalize(viewPos - fragPos);
    vec3 L = normalize(-sunDir);
    float ndl = max(dot(n, L), 0.0);
    float sh = ndl > 0.0 ? shadowAt(n) : 0.0;
    vec3 amb = mix(groundAmb, skyAmb, n.y * 0.5 + 0.5);
    vec3 diff = base * (1.0 - metal * 0.6);
    vec3 col = diff * amb * ao;
    col += diff * sunColor * ndl * sh;
    vec3 h = normalize(L + v);
    float shin = mix(180.0, 8.0, rough);
    vec3 specCol = mix(vec3(0.04), base, metal);
    col += specCol * sunColor * pow(max(dot(n, h), 0.0), shin) * (1.0 - rough * 0.7) * sh * 2.0;
    for (int i = 0; i < lightCount; i++) {
        vec3 d = lightPos[i].xyz - fragPos;
        float dist = length(d);
        float att = clamp(1.0 - dist / lightPos[i].w, 0.0, 1.0);
        att *= att;
        vec3 ld = d / max(dist, 0.001);
        vec3 lc = lightCol[i].rgb * lightCol[i].a * att;
        col += diff * lc * max(dot(n, ld), 0.0);
        col += specCol * lc * pow(max(dot(n, normalize(ld + v)), 0.0), shin) * (1.0 - rough * 0.6);
    }
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0);
    col += rim * (skyAmb * 0.5 + sunColor * 0.15) * ao * 0.6;
    col += emit + (matId == 17 ? vec3(0.0) : base * emissive);
    col = mix(col, vec3(1.6), flash);

    float dist = length(viewPos - fragPos);
    float fog = 1.0 - exp(-pow(dist * fogDensity, 1.6));
    finalColor = vec4(mix(col, fogColor, fog), 1.0);
}
)";

// Depth-only pass used to render the sun's shadow map.
static const char* DEPTH_VS = R"(#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
void main() { gl_Position = mvp * vec4(vertexPosition, 1.0); }
)";
static const char* DEPTH_FS = R"(#version 330
out vec4 finalColor;
void main() { finalColor = vec4(1.0); }
)";

// Shared fullscreen vertex shader (raylib supplies mvp for 2D quads).
static const char* SCREEN_VS = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord;
out vec4 fragColor;
void main() { fragTexCoord = vertexTexCoord; fragColor = vertexColor; gl_Position = mvp * vec4(vertexPosition, 1.0); }
)";

// Procedural sky: gradient, sun/moon, stars and drifting clouds.
static const char* SKY_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform vec2 resolution;
uniform vec3 skyTop;
uniform vec3 skyHorizon;
uniform vec3 sunCol;
uniform vec2 sunScreen;
uniform float sunSize;
uniform float stars;
uniform float clouds;
uniform float camX;
uniform float time;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float v = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { v += a * noise(p); p *= 2.0; a *= 0.5; } return v; }
void main() {
    vec2 uv = gl_FragCoord.xy / resolution;
    float aspect = resolution.x / resolution.y;
    vec3 col = mix(skyHorizon, skyTop, pow(clamp(uv.y * 1.15 - 0.05, 0.0, 1.0), 0.8));
    vec2 sp = vec2((uv.x - sunScreen.x) * aspect, uv.y - sunScreen.y);
    float d = length(sp);
    col += sunCol * smoothstep(sunSize, sunSize * 0.85, d) * 3.0;
    col += sunCol * exp(-d * 5.0) * 0.55;
    col += sunCol * exp(-d * 1.6) * 0.18;
    vec2 sv = vec2(uv.x * aspect + camX * 0.002, uv.y);
    if (stars > 0.0) {
        vec2 c = floor(sv * 260.0);
        float s = step(0.9965, hash(c)) * smoothstep(0.25, 0.7, uv.y);
        float tw = 0.6 + 0.4 * sin(time * 3.0 + hash(c + 1.0) * 30.0);
        col += vec3(0.9, 0.95, 1.0) * s * tw * stars * 1.5;
    }
    if (clouds > 0.0) {
        vec2 cp = vec2(sv.x * 2.2 + time * 0.012 + camX * 0.004, uv.y * 5.0);
        float c = fbm(cp) * smoothstep(0.2, 0.55, uv.y) * smoothstep(1.0, 0.6, uv.y);
        float m = smoothstep(0.45, 0.75, c);
        vec3 cc = mix(skyHorizon * 1.1, sunCol * 0.8 + skyTop * 0.3, 0.4 + 0.6 * (1.0 - uv.y));
        col = mix(col, cc, m * clouds);
    }
    finalColor = vec4(col, 1.0);
}
)";

// Bloom bright-pass with a soft knee.
static const char* BRIGHT_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float threshold;
void main() {
    vec3 c = texture(texture0, fragTexCoord).rgb;
    float l = max(max(c.r, c.g), c.b);
    float k = clamp((l - threshold + 0.5) / 1.0, 0.0, 1.0);
    k = k * k * 0.5;
    float w = max(k, l - threshold) / max(l, 0.0001);
    finalColor = vec4(c * max(w, 0.0), 1.0);
}
)";

// Separable 9-tap gaussian blur.
static const char* BLUR_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 dir;
void main() {
    float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
    vec3 c = texture(texture0, fragTexCoord).rgb * w[0];
    for (int i = 1; i < 5; i++) {
        c += texture(texture0, fragTexCoord + dir * float(i)).rgb * w[i];
        c += texture(texture0, fragTexCoord - dir * float(i)).rgb * w[i];
    }
    finalColor = vec4(c, 1.0);
}
)";

// Final composite: bloom, ACES tonemap, FXAA-style edge smoothing, grading, vignette.
static const char* POST_FS = R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D bloomTex;
uniform sampler2D bloomTex2;
uniform vec2 texel;
uniform float exposure;
uniform float bloomStrength;
uniform vec3 grade;
uniform float hurt;
uniform float slowmo;
uniform float time;
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }
vec3 tm(vec3 c) { return aces(c * exposure); }
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
void main() {
    vec2 uv = fragTexCoord;
    float ca = 0.0015 + hurt * 0.006;
    vec2 off = (uv - 0.5) * ca;
    vec3 c;
    c.r = texture(texture0, uv + off).r;
    c.g = texture(texture0, uv).g;
    c.b = texture(texture0, uv - off).b;
    // Lightweight FXAA: blend along strong luma edges.
    vec3 n = texture(texture0, uv + vec2(0, texel.y)).rgb;
    vec3 s = texture(texture0, uv - vec2(0, texel.y)).rgb;
    vec3 e = texture(texture0, uv + vec2(texel.x, 0)).rgb;
    vec3 w = texture(texture0, uv - vec2(texel.x, 0)).rgb;
    float ln = luma(tm(n)), ls = luma(tm(s)), le = luma(tm(e)), lw = luma(tm(w)), lc = luma(tm(c));
    float range = max(max(ln, ls), max(max(le, lw), lc)) - min(min(ln, ls), min(min(le, lw), lc));
    if (range > 0.08) {
        vec2 dirv = vec2(-((ln + ls) - (le + lw)), (le + lw) - (ln + ls)) ;
        dirv = normalize(dirv + 1e-5) * texel * 0.9;
        vec3 a = texture(texture0, uv + dirv).rgb, b = texture(texture0, uv - dirv).rgb;
        c = mix(c, (a + b) * 0.5, 0.55);
    }
    vec3 bloom = texture(bloomTex, uv).rgb + texture(bloomTex2, uv).rgb * 0.8;
    vec3 col = c + bloom * bloomStrength;
    col = tm(col);
    col = pow(col, vec3(1.0 / 1.05));
    col *= grade;
    float l = luma(col);
    col = mix(vec3(l), col, 1.12 - slowmo * 0.55);
    col = mix(col, col * vec3(0.75, 0.6, 1.25), slowmo * 0.35);
    vec2 vc = uv - 0.5;
    col *= 1.0 - dot(vc, vc) * (0.75 + hurt * 1.6);
    col = mix(col, vec3(0.9, 0.05, 0.08), hurt * 0.22 * smoothstep(0.2, 0.75, length(vc)));
    float grain = fract(sin(dot(uv * (time + 1.0), vec2(12.9898, 78.233))) * 43758.5453);
    col += (grain - 0.5) * 0.018;
    finalColor = vec4(col, 1.0);
}
)";

// Additive / alpha particle billboards with HDR intensity.
static const char* PARTICLE_FS = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float intensity;
void main() {
    vec4 t = texture(texture0, fragTexCoord);
    finalColor = vec4(fragColor.rgb * intensity, t.a * fragColor.a);
}
)";
static const char* PARTICLE_VS = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord;
out vec4 fragColor;
void main() { fragTexCoord = vertexTexCoord; fragColor = vertexColor; gl_Position = mvp * vec4(vertexPosition, 1.0); }
)";
