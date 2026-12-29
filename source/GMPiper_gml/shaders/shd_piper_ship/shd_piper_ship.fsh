// The stage of the page "The treasure map": a captain and his parrot on a ship, worked out for every point of the picture. No models, no
// pictures. scr_piper_ship sends the camera, and the mouths that GMPiper gives for the sound that is heard.
precision highp float;
varying vec2 v_uv;
uniform vec4 u_view;    // aspect, seconds, how near, how much the ship rolls
uniform vec3 u_eye;     // the camera
uniform vec3 u_at;      // and what it looks at
uniform vec4 u_mouth;   // the captain: open, wide, round (0..1), loudness
uniform vec4 u_man;     // his head: turned, nodded, tilted; the eye is closed (0..1)
uniform vec4 u_beak;    // the parrot: beak open, loudness, a wing up (0..1), the eye is closed (0..1)
uniform vec4 u_bird;    // its head: turned, nodded, tilted, how high it hops

float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
mat2 turn(float a) { float c = cos(a); float s = sin(a); return mat2(c, -s, s, c); }
float box(vec3 p, vec3 b, float r) { vec3 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0) - r; }
float ball(vec3 p, vec3 r) { float k = length(p / r); return k * (k - 1.0) / max(length(p / (r * r)), 0.0001); }
float rod(vec3 p, vec3 a, vec3 b, float r) { vec3 q = p - a; vec3 d = b - a; return length(q - d * clamp(dot(q, d) / dot(d, d), 0.0, 1.0)) - r; }
float horn(vec3 p, vec3 a, vec3 b, float r1, float r2) { vec3 q = p - a; vec3 d = b - a; float h = clamp(dot(q, d) / dot(d, d), 0.0, 1.0); return (length(q - d * h) - mix(r1, r2, h)) * 0.9; }
float can(vec3 p, float r, float h) { vec2 d = vec2(length(p.xz) - r, abs(p.y) - h); return min(max(d.x, d.y), 0.0) + length(max(d, 0.0)); }
float ring(vec3 p, float r, float w) { return length(vec2(length(p.xy) - r, p.z)) - w; }
float soft(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
float carve(float a, float b, float k) { return -soft(-a, b, k); }

vec2 best;
void add(float d, float m) { if (d < best.x) best = vec2(d, m); }

const vec3 MAN = vec3(-1.30, 0.0, 0.0);
const vec3 BIRD = vec3(1.42, 0.10, 0.15);

vec3 head_of_man(vec3 p) {
    vec3 q = p - MAN - vec3(0.0, -0.95, 0.0);
    q.xy = turn(u_man.z) * q.xy;
    q.yz = turn(u_man.y) * q.yz;
    q.xz = turn(u_man.x) * q.xz;
    return q + vec3(0.0, -0.95, 0.0);
}
vec3 head_of_bird(vec3 p) {
    vec3 q = p - BIRD - vec3(0.0, u_bird.w, 0.0);
    q.xy = turn(u_bird.z) * q.xy;
    q.yz = turn(u_bird.y) * q.yz;
    q.xz = turn(u_bird.x) * q.xz;
    return q;
}

// materials: 1 skin, 2 beard, 3 white of an eye, 4 inside of a mouth, 5 teeth, 6 dark cloth, 7 coat, 8 gold, 9 shirt, 10 wood, 11 parrot red, 12 parrot blue,
// 13 white cheek, 14 beak, 15 map, 16 rope, 17 iron, 18 light, 19 tongue, 20 red cloth, 21 hat, 22 parrot tail, 23 feather
void captain(vec3 p) {
    vec3 s = p - MAN;
    float near = length(s - vec3(0.0, max(s.y, -4.5) < -0.4 ? s.y : -0.4, 0.0)) - 2.35;
    if (near > 0.3) { best.x = min(best.x, near); return; }
    vec3 q = head_of_man(p);
    float o = u_mouth.x;
    float w = 0.22 + 0.10 * u_mouth.y - 0.09 * u_mouth.z;
    float d = ball(q, vec3(0.76, 0.92, 0.80));
    d = soft(d, ball(q - vec3(0.0, -0.44 - 0.12 * o, 0.12), vec3(0.54, 0.42, 0.54)), 0.30);
    d = soft(d, ball(q - vec3(0.0, -0.10, 0.84), vec3(0.17, 0.17, 0.19)), 0.12);
    d = soft(d, ball(q - vec3(0.0, 0.05, 0.76), vec3(0.08, 0.24, 0.09)), 0.10);
    vec3 e = vec3(abs(q.x), q.yz);
    d = soft(d, ball(e - vec3(0.78, -0.02, 0.02), vec3(0.11, 0.20, 0.14)), 0.06);
    d = soft(d, ball(e - vec3(0.42, -0.14, 0.56), vec3(0.20, 0.15, 0.16)), 0.12);
    d = carve(d, ball(e - vec3(0.29, 0.15, 0.86), vec3(0.20, 0.16, 0.16)), 0.10);
    vec3 mo = q - vec3(0.0, -0.50 - 0.05 * o + 0.35 * q.x * q.x * (0.9 - o), 0.76 + 0.05 * u_mouth.z);
    float hole = ball(mo, vec3(w, 0.018 + 0.16 * o + 0.03 * u_mouth.z, 0.30));
    float lips = ball(mo - vec3(0.0, 0.0, 0.0), vec3(w + 0.055, 0.07 + 0.16 * o + 0.03 * u_mouth.z, 0.17 + 0.04 * u_mouth.z));
    float inner = d + 0.08;
    // the beard, with a gap for the mouth, and the moustache above it
    float n = 0.05 * noise(vec2(q.x * 9.0, q.y * 5.0 + 3.0)) + 0.03 * noise(vec2(q.x * 21.0, q.y * 9.0));
    float b = soft(ball(q - vec3(0.0, -0.66 - 0.12 * o, 0.20), vec3(0.66, 0.50, 0.56)), horn(q, vec3(0.0, -0.80 - 0.12 * o, 0.40), vec3(0.05 * sin(u_view.y * 1.7), -1.55 - 0.14 * o, 0.46), 0.42, 0.10), 0.25);
    b = soft(b, rod(e, vec3(0.70, 0.10, 0.10), vec3(0.62, -0.50, 0.22), 0.11), 0.2) - n;
    b = max(b, q.y + 0.24 - 0.30 * abs(q.x) * step(0.3, abs(q.x)) - 0.55 * smoothstep(0.55, 0.75, abs(q.x)));
    b = carve(b, ball(mo, vec3(w + 0.10, 0.10 + 0.17 * o, 0.5)), 0.06);
    d = soft(d, lips, 0.06);
    d = carve(d, hole, 0.03);
    b = max(b, -hole);
    add(d, 1.0);
    add(b * 0.8, 2.0);
    if (q.z > 0.2) {
        vec3 m = e - vec3(0.0, -0.29, 0.88);
        float t = soft(horn(m, vec3(0.03, 0.0, 0.02), vec3(0.34, -0.10, -0.10), 0.095, 0.085), horn(m, vec3(0.34, -0.10, -0.10), vec3(0.60, 0.10, -0.24), 0.085, 0.015), 0.06);
        add((t - n * 0.35) * 0.85, 2.0);
        add(max(inner, hole - 0.05), 4.0);
        add(max(box(mo - vec3(0.0, 0.03 + 0.11 * o, 0.0), vec3(w * 0.8, 0.045, 0.06), 0.03), hole - 0.02), 5.0);
        add(max(ball(mo - vec3(0.0, -0.12 * o - 0.05, -0.04), vec3(w * 0.7, 0.08, 0.16)), hole - 0.02), 19.0);
        // one eye, one patch
        vec3 c = q - vec3(0.285, 0.15, 0.60);
        add(length(c) - 0.165, 3.0);
        add(max(length(c) - 0.185, mix(0.075, -0.17, u_man.w) - c.y + 0.10 * c.z), 1.0);
        add(max(length(c) - 0.182, c.y + 0.115), 1.0);
        c = q - vec3(-0.29, 0.13, 0.66);
        add(ball(c, vec3(0.24, 0.21, 0.16)), 6.0);
        float br = 0.09 * u_mouth.w;
        add(rod(e, vec3(0.12, 0.37 + br, 0.82), vec3(0.46, 0.42 + br * 0.6, 0.68), 0.06) - n * 0.4, 2.0);
    }
    // the string of the patch, the earring
    d = abs(dot(q - vec3(-0.1, 0.36, 0.0), normalize(vec3(0.42, 0.9, 0.0)))) - 0.018;
    add(max(d, ball(q, vec3(0.80, 0.96, 0.84))), 6.0);
    add(ring((q - vec3(0.86, -0.30, 0.05)).zyx, 0.10, 0.022), 8.0);
    // the hat: a crown, a brim that is turned up at the front, a skull on it, a feather
    vec3 h = q - vec3(0.0, 0.52, -0.02);
    h.yz = turn(-0.10) * h.yz;
    add(ball(h - vec3(0.0, 0.10, -0.06), vec3(0.80, 0.52, 0.80)), 21.0);
    float up = 0.52 * exp(-1.5 * h.x * h.x) * smoothstep(0.35, 0.95, abs(h.z)) + 0.05;
    vec3 k = h - vec3(0.0, 0.06 + up - 0.10 * abs(h.x), 0.0);
    d = max(length(k.xz * vec2(0.78, 1.0)) - 1.02, abs(k.y) - 0.035);
    add(d * 0.55, 21.0);
    add((length(vec2(length(k.xz * vec2(0.78, 1.0)) - 1.02, k.y)) - 0.05) * 0.55, 8.0);
    vec3 z = h - vec3(0.0, 0.42, 0.93);
    if (length(z) < 0.6) {
        add(ball(z - vec3(0.0, 0.05, 0.0), vec3(0.15, 0.14, 0.09)), 9.0);
        add(box(z - vec3(0.0, -0.08, 0.02), vec3(0.075, 0.05, 0.05), 0.02), 9.0);
        add(length(vec3(abs(z.x) - 0.06, z.y - 0.05, z.z - 0.085)) - 0.042, 6.0);
        vec3 c = vec3(abs(z.x), z.y + 0.02, z.z + 0.02);
        add(rod(c, vec3(0.0, -0.05, 0.0), vec3(0.24, -0.15, 0.0), 0.022), 9.0);
        add(rod(c, vec3(0.0, 0.05, 0.0), vec3(0.24, 0.17, 0.0), 0.022), 9.0);
    }
    // body: coat, shirt, collar, buttons, sash
    d = ball(s - vec3(0.0, -2.10, -0.15), vec3(1.38, 1.10, 0.72));
    d = soft(d, ball(vec3(abs(s.x) - 1.12, s.y + 1.62, s.z + 0.10), vec3(0.36, 0.34, 0.38)), 0.15);
    float gap = 0.24 + 0.16 * (s.y + 1.2);
    d = soft(d, max(length(s.xz * vec2(1.0, 1.7) + vec2(0.0, 0.25)) - 1.22 - 0.10 * (-2.0 - s.y), s.y + 2.0) * 0.6, 0.2);     // the coat goes down to the deck
    add(d, 7.0);
    add(max(d - 0.03, abs(s.x) - gap) , 9.0);
    add(max(d - 0.055, abs(abs(s.x) - gap - 0.03) - 0.035), 8.0);
    vec3 u = vec3(abs(s.x) - gap - 0.19, s.y, s.z);
    u.y -= 0.30 * clamp(floor((u.y + 1.75) / 0.30 + 0.5), -2.0, 1.0) - 1.75;
    add(max(length(vec2(u.x, u.y)) - 0.065, d - 0.075), 8.0);
    add(rod(vec3(abs(s.x), s.yz), vec3(0.18, -1.02, 0.42), vec3(0.62, -1.06, 0.10), 0.13), 7.0);
    add(rod(s, vec3(0.0, -1.35, -0.05), vec3(0.0, -0.8, 0.0), 0.33), 1.0);
    // a hand with a hook, on the rail side
    vec3 a = vec3(s.x - 1.22, s.y + 1.75, s.z - 0.55);
    add(rod(a, vec3(-0.12, 0.05, -0.55), vec3(0.05, -0.12, 0.05), 0.23), 7.0);
    add(can((a - vec3(0.07, -0.10, 0.14)).xzy, 0.20, 0.05) - 0.02, 8.0);
    vec3 g = a - vec3(0.10, 0.10, 0.34);
    add(max(ring(g.zyx, 0.16, 0.035), -(g.z + 0.02) * 0.7 - g.y * 0.7 - 0.06), 17.0);
}
void parrot(vec3 p) {
    vec3 s = p - BIRD - vec3(0.0, u_bird.w, 0.0);
    float near = length(s - vec3(0.0, -0.6, 0.0)) - 1.85;
    if (near > 0.3) { best.x = min(best.x, near); return; }
    vec3 q = head_of_bird(p);
    float o = u_beak.x;
    vec3 e = vec3(abs(q.x), q.yz);
    float n = 0.018 * noise(vec2(q.x * 16.0, q.y * 13.0));
    float d = ball(q, vec3(0.54, 0.56, 0.56));
    // feathers on top
    float up = 0.10 * u_beak.y;
    d = soft(d, horn(q, vec3(0.0, 0.42, -0.10), vec3(0.0, 0.80 + up, -0.34), 0.16, 0.03), 0.10);
    d = soft(d, horn(e, vec3(0.08, 0.40, -0.16), vec3(0.16, 0.68 + up, -0.44), 0.14, 0.03), 0.10);
    // the body
    vec3 b = s - vec3(0.0, -0.98, -0.12);
    d = soft(d, ball(b, vec3(0.62, 0.86, 0.58)), 0.35) - n;
    add(d, 11.0);
    add(ball(e - vec3(0.31, 0.03, 0.30), vec3(0.25, 0.26, 0.24)), 13.0);
    vec3 c = e - vec3(0.36, 0.10, 0.40);
    add(length(c) - 0.135, 3.0);
    add(max(length(c) - 0.155, mix(0.05, -0.15, u_beak.w) - c.y), 13.0);
    // the beak: the upper half is a hook, the lower one opens
    vec3 k = q - vec3(0.0, 0.05, 0.46);
    k.yz = turn(-0.28 * o) * k.yz;
    d = soft(horn(k, vec3(0.0, 0.0, 0.0), vec3(0.0, 0.01, 0.30), 0.22, 0.17), horn(k, vec3(0.0, 0.01, 0.30), vec3(0.0, -0.34, 0.42), 0.16, 0.015), 0.10);
    add(max(d, -(length(k - vec3(0.0, -0.30, 0.10)) - 0.20)) * 0.9, 14.0);
    k = q - vec3(0.0, -0.10, 0.42);
    k.yz = turn(0.95 * o) * k.yz;
    d = horn(k, vec3(0.0, -0.04, 0.0), vec3(0.0, -0.11, 0.25), 0.16, 0.06);
    add(max(d, k.y + 0.02 - 0.2 * k.z) * 0.9, 24.0);
    add(horn(k, vec3(0.0, -0.02, 0.0), vec3(0.0, 0.0, 0.17), 0.07, 0.045), 19.0);
    // wings: one points at things
    for (int i = 0; i < 2; i++) {
        float side = i == 0 ? 1.0 : -1.0;
        vec3 w = vec3(b.x * side - 0.56, b.y - 0.38, b.z + 0.02);
        float lift = i == 0 ? 0.12 : 0.12 + 1.75 * u_beak.z;
        w.xy = turn(lift) * w.xy;
        vec3 v = w - vec3(0.05, -0.58, 0.0);
        d = ball(v, vec3(0.13, 0.74, 0.38 - 0.10 * smoothstep(0.2, -0.7, v.y)));
        d += 0.02 * abs(sin(v.y * 9.0 + v.z * 5.0));
        add(d * 0.85, 12.0);
    }
    // tail and feet
    vec3 t = s - vec3(0.0, -1.55, -0.45);
    t.yz = turn(-0.35) * t.yz;
    add(box(vec3(abs(t.x) - 0.10, t.y + 0.55, t.z), vec3(0.13, 0.75, 0.05), 0.04), 22.0);
    vec3 f = vec3(abs(s.x) - 0.24, s.y + 1.80, s.z - 0.12);
    f.x -= clamp(floor(f.x / 0.10 + 0.5), -1.0, 1.0) * 0.10;
    add(rod(f, vec3(0.0, 0.0, -0.10), vec3(0.0, -0.02, 0.24), 0.05), 17.0);
}
vec2 map(vec3 p) {
    best = vec2(60.0, 0.0);
    captain(p);
    parrot(p);
    // the barrel under the parrot, with the map on it
    vec3 q = p - vec3(1.42, -2.62, 0.10);
    float r = 0.92 + 0.10 * cos(q.y * 1.5);
    float d = can(q, r, 0.86);
    add(d * 0.9, 10.0);
    add(max(abs(length(q.xz) - r) - 0.03, abs(abs(q.y) - 0.60) - 0.06), 17.0);
    q = p - vec3(1.30, -2.20, 1.10);
    q.yz = turn(0.18) * q.yz;
    q.xy = turn(0.06) * q.xy;
    q.z += 0.10 * q.x * q.x - 0.03 * sin(q.x * 6.0 + q.y * 4.0);
    add(box(q, vec3(0.72, 0.50, 0.012), 0.01) * 0.8, 15.0);
    add(rod(q, vec3(-0.74, 0.50, 0.02), vec3(0.74, 0.50, 0.02), 0.06), 15.0);
    // the rail of the ship behind them
    if (p.z < 0.2) {
        q = p - vec3(0.0, -1.38, -1.75);
        add(box(q, vec3(9.0, 0.09, 0.20), 0.05), 10.0);
        vec3 b = q;
        b.x -= 0.62 * floor(b.x / 0.62 + 0.5);
        add(max((length(b.xz) - 0.10 - 0.045 * cos(q.y * 9.0)) * 0.7, abs(q.y + 0.75) - 0.70), 10.0);
        add(box(q - vec3(0.0, -1.50, 0.0), vec3(9.0, 0.10, 0.22), 0.04), 10.0);
        // the mast and its ropes, a lantern
        add(can(p - vec3(-3.65, 1.0, -1.0), 0.24, 5.0), 10.0);
        for (int i = 0; i < 3; i++) add(rod(p, vec3(-3.4 + 0.25 * float(i), 5.0, -1.2), vec3(-0.75 + 0.75 * float(i) - 2.2, -1.4, -1.8), 0.022), 16.0);
    }
    q = p - vec3(0.12, 1.72, -0.70);
    q.xy = turn(0.10 * sin(u_view.y * 1.3) - u_view.w * 2.0) * (q.xy - vec2(0.0, 1.6)) + vec2(0.0, 1.6);
    add(rod(q, vec3(0.0, 0.36, 0.0), vec3(0.0, 3.0, 0.0), 0.02), 16.0);
    add(horn(q, vec3(0.0, 0.20, 0.0), vec3(0.0, 0.34, 0.0), 0.24, 0.06), 17.0);
    add(can(q - vec3(0.0, -0.26, 0.0), 0.23, 0.035) - 0.01, 17.0);
    vec3 b = vec3(abs(q.x) - 0.15, q.y, abs(q.z) - 0.15);
    add(rod(b, vec3(0.0, -0.24, 0.0), vec3(0.0, 0.18, 0.0), 0.018), 17.0);
    add(ball(q - vec3(0.0, -0.04, 0.0), vec3(0.075, 0.14 + 0.02 * sin(u_view.y * 13.0), 0.075)), 18.0);
    return best;
}
vec3 normal(vec3 p) {
    vec3 n = vec3(0.0);
    for (int i = 0; i < 4; i++) {
        float k = float(i);
        vec3 e = vec3(k == 0.0 || k == 3.0 ? 1.0 : -1.0, k > 1.5 ? 1.0 : -1.0, k == 1.0 || k == 3.0 ? 1.0 : -1.0);
        n += e * map(p + e * 0.004).x;
    }
    return normalize(n);
}
float shadow(vec3 p, vec3 l) {
    float t = 0.08;
    float k = 1.0;
    for (int i = 0; i < 20; i++) {
        float d = map(p + l * t).x;
        k = min(k, 7.0 * d / t);
        t += clamp(d, 0.06, 0.5);
        if (k < 0.02 || t > 4.5) break;
    }
    return clamp(k, 0.0, 1.0);
}
const vec3 SUN = vec3(0.17, 0.115, -0.98);
float palm(vec2 p, float lean) {        // a flat palm tree, its foot at 0, one unit high
    p.x -= lean * p.y * p.y;
    float d = max(abs(p.x) - 0.030 + 0.012 * p.y, max(-p.y, p.y - 1.0));
    p.y -= 1.0;
    for (int i = 0; i < 6; i++) {
        float k = -0.35 + float(i) * 0.77;
        vec2 f = vec2(cos(k), sin(k) * 0.75 + 0.18);
        float along = dot(p, f);
        float c = abs(p.x * f.y - p.y * f.x + 0.75 * along * along * (f.x > 0.0 ? -1.0 : 1.0) * abs(f.x));
        d = min(d, max(c - 0.055 * (1.0 - along / 0.62), max(-along, along - 0.60)));
    }
    return d;
}
vec3 sky(vec3 d) {
    float h = max(d.y, 0.0);
    vec3 c = mix(vec3(1.55, 0.62, 0.22), vec3(0.75, 0.24, 0.36), smoothstep(0.0, 0.16, h));
    c = mix(c, vec3(0.16, 0.13, 0.38), smoothstep(0.10, 0.45, h));
    c = mix(c, vec3(0.04, 0.05, 0.18), smoothstep(0.40, 0.90, h));
    float s = dot(d, normalize(SUN));
    c += vec3(1.3, 0.60, 0.18) * 0.55 * exp(-(1.0 - s) * 26.0);
    c = mix(c, vec3(3.0, 2.0, 0.95), smoothstep(0.9962, 0.9968, s));
    // long clouds, lit from below
    vec2 g = vec2(d.x / (h + 0.22) * 1.3 + u_view.y * 0.010, h * 17.0);
    float n = noise(g) * 0.6 + noise(g * 2.3 + 5.0) * 0.4;
    c = mix(c, mix(vec3(1.6, 0.55, 0.28), vec3(0.34, 0.14, 0.32), smoothstep(0.03, 0.30, h)), smoothstep(0.52, 0.75, n) * smoothstep(0.02, 0.07, h) * 0.8);
    vec2 st = d.xy / -min(d.z, -0.05) * 60.0;
    c += step(0.985, hash(floor(st))) * smoothstep(0.25, 0.6, h) * 0.6 * smoothstep(0.5, 0.0, length(fract(st) - 0.5));
    return c;
}
vec3 far_away(vec3 o, vec3 d) {
    vec3 c;
    vec2 a = vec2(d.x / -d.z, d.y / -d.z);
    if (d.y > 0.0) c = sky(d);
    else {
        float t = 2.6 / max(-d.y, 0.004);
        vec2 w = (o.xz + d.xz * t) * vec2(0.55, 0.9);
        float k = 1.0 / (1.0 + t * 0.045);
        vec3 n = normalize(vec3(k * 0.45 * (noise(w * 1.3 + u_view.y * 0.5) + 0.5 * noise(w * 3.7 - u_view.y * 0.8) - 0.75), 1.0, k * 0.8 * (noise(w * 1.1 + 9.0 + u_view.y * 0.4) + 0.5 * noise(w * 3.1 + u_view.y * 0.9) - 0.75)));
        vec3 r = reflect(d, n);
        r.y = abs(r.y);
        float f = 0.12 + 0.88 * pow(1.0 - max(dot(n, -d), 0.0), 4.0);
        c = mix(vec3(0.03, 0.09, 0.16), min(sky(r), vec3(2.2, 1.6, 1.0)), f);
    }
    // the island of the treasure
    float hill = 0.105 * exp(-5.0 * (a.x + 0.20) * (a.x + 0.20) * 3.0) + 0.05 * exp(-30.0 * (a.x - 0.10) * (a.x - 0.10)) + 0.05 * exp(-40.0 * (a.x + 0.52) * (a.x + 0.52)) + 0.004 * sin(a.x * 90.0);
    hill -= 0.028;
    float i = smoothstep(0.003, 0.0, a.y - hill) * step(0.0, a.y);
    for (int j = 0; j < 7; j++) {
        float x = -0.56 + 0.115 * float(j) + 0.02 * sin(float(j) * 7.0);
        float foot = 0.105 * exp(-15.0 * (x + 0.20) * (x + 0.20)) + 0.05 * exp(-30.0 * (x - 0.10) * (x - 0.10)) + 0.05 * exp(-40.0 * (x + 0.52) * (x + 0.52)) - 0.034;
        float size = 0.085 + 0.02 * sin(float(j) * 4.0);
        if (abs(a.x - x) < 0.09) i = max(i, smoothstep(0.02, 0.0, palm((a - vec2(x, foot)) / size, 0.18 * sin(float(j) * 3.0 + 1.0))) * step(0.0, a.y));
    }
    c = mix(c, mix(vec3(0.24, 0.07, 0.14), vec3(0.10, 0.04, 0.12), smoothstep(0.0, 0.10, a.y)), i);
    return c;
}
vec3 shade(vec3 p, vec3 rd, float id, vec3 n) {
    vec3 col = vec3(0.5);
    vec3 glow = vec3(0.0);
    float shine = 0.2;
    float hard = 24.0;
    float metal = 0.0;
    float thin = 0.0;
    vec3 q = head_of_man(p);
    if (id < 1.5) {
        col = vec3(0.78, 0.42, 0.27);
        col = mix(col, vec3(0.92, 0.30, 0.22), 0.6 * smoothstep(0.30, 0.05, length(vec3(abs(q.x) - 0.42, q.y + 0.14, q.z - 0.66))) + 0.6 * smoothstep(0.24, 0.10, length(q - vec3(0.0, -0.10, 0.98))));
        vec3 mo = q - vec3(0.0, -0.50 - 0.05 * u_mouth.x + 0.35 * q.x * q.x * (0.9 - u_mouth.x), 0.76);
        col = mix(col, vec3(0.62, 0.20, 0.17), smoothstep(0.03, 0.0, ball(mo, vec3(0.28 + 0.10 * u_mouth.y - 0.09 * u_mouth.z, 0.07 + 0.17 * u_mouth.x, 0.5))) * step(0.4, q.z));
        thin = 0.35;
        shine = 0.4;
    }
    else if (id < 2.5) { col = mix(vec3(0.34, 0.11, 0.04), vec3(0.62, 0.25, 0.09), noise(vec2(q.x * 26.0, q.y * 6.0))); thin = 0.4; shine = 0.3; }
    else if (id < 3.5) {
        col = vec3(0.92);
        shine = 1.6;
        hard = 90.0;
        vec3 c = q - vec3(0.285, 0.15, 0.60);
        vec3 look = normalize(vec3(0.10, -0.04, 1.0));
        vec3 iris = vec3(0.10, 0.45, 0.40);
        if (p.x > 0.2) {
            vec3 b = head_of_bird(p);
            c = vec3(abs(b.x) - 0.36, b.y - 0.10, b.z - 0.40);
            look = normalize(vec3(b.x < 0.0 ? 0.62 : 0.30, 0.0, 1.0));
            iris = vec3(1.0, 0.72, 0.10);
        }
        float a = dot(normalize(c), look);
        if (a > 0.84) col = iris * (0.6 + 0.6 * smoothstep(0.84, 0.96, a));
        if (a > 0.94) col = vec3(0.01);
    }
    else if (id < 4.5) { col = vec3(0.16, 0.015, 0.02); shine = 0.4; }
    else if (id < 5.5) { col = abs(q.x + 0.10) < 0.045 ? vec3(1.0, 0.65, 0.15) : vec3(0.92, 0.88, 0.76); shine = 0.9; hard = 60.0; }
    else if (id < 6.5) { col = vec3(0.025, 0.022, 0.03); shine = 0.6; hard = 30.0; }
    else if (id < 7.5) { col = vec3(0.055, 0.12, 0.30) * (0.8 + 0.4 * noise(p.xy * 26.0)); thin = 0.25; }
    else if (id < 8.5) { col = vec3(1.0, 0.66, 0.20); metal = 1.0; shine = 1.2; hard = 50.0; }
    else if (id < 9.5) { col = vec3(0.92, 0.87, 0.76) * (p.y < -1.0 ? 0.85 + 0.15 * sin(p.x * 60.0 + 4.0 * sin(p.y * 3.0)) : 1.0); }
    else if (id < 10.5) {
        vec2 g = p.z < -0.8 ? (p.x < -3.2 ? p.yx : p.xy) * vec2(1.0, 6.0) : vec2(p.y * 1.0, atan(p.x - 1.42, p.z - 0.10) * 5.0);
        float k = noise(g * vec2(1.6, 5.0));
        col = mix(vec3(0.20, 0.09, 0.04), vec3(0.50, 0.26, 0.12), k);
        if (p.z > -0.8) col *= 0.45 + 0.55 * smoothstep(0.0, 0.10, abs(fract(g.y * 0.62) - 0.5));
        shine = 0.35;
    }
    else if (id < 11.5) {
        vec3 b = head_of_bird(p);
        float f = noise(vec2(b.x * 14.0, b.y * 18.0));
        col = mix(vec3(0.70, 0.03, 0.03), vec3(1.0, 0.13, 0.04), f);
        if (b.y < -0.4) { vec2 g = vec2(b.x * 6.0, b.y * 7.0); g.x += 0.5 * mod(floor(g.y), 2.0); vec2 r = fract(g) - vec2(0.5, 0.9); col *= 0.72 + 0.35 * smoothstep(0.62, 0.45, length(r * vec2(1.0, 0.8))); }
        thin = 0.4;
    }
    else if (id < 12.5) {
        float y = p.y - BIRD.y + 0.55 + 0.05 * sin(p.z * 14.0);
        if (u_beak.z > 0.1 && p.x < BIRD.x) y = (p.x - BIRD.x + 0.60) * 1.0 * u_beak.z + y * (1.0 - u_beak.z);
        col = y > -0.10 ? vec3(0.90, 0.06, 0.03) : (y > -0.42 ? vec3(1.0, 0.70, 0.06) : vec3(0.05, 0.22, 0.85));
        col *= 0.75 + 0.35 * smoothstep(0.1, 0.4, abs(fract(p.z * 6.0 + p.y * 1.5) - 0.5));
        thin = 0.35;
        shine = 0.35;
    }
    else if (id < 13.5) { vec3 b = head_of_bird(p); col = vec3(0.95, 0.90, 0.84); if (abs(fract(b.y * 11.0 + 1.6 * abs(b.x)) - 0.5) < 0.10 && b.y < 0.02) col = vec3(0.75, 0.12, 0.08); thin = 0.3; }
    else if (id < 14.5) { vec3 b = head_of_bird(p); col = mix(vec3(0.95, 0.86, 0.66), vec3(0.05, 0.045, 0.05), smoothstep(0.02, -0.12, b.y - 0.05 * b.z)); shine = 1.1; hard = 60.0; }
    else if (id < 15.5) {
        // the map: islands, a dotted way, a red cross
        vec3 m = p - vec3(1.30, -2.20, 1.10);
        m.yz = turn(0.18) * m.yz;
        m.xy = turn(0.06) * m.xy;
        col = vec3(0.90, 0.72, 0.42) * (0.80 + 0.30 * noise(m.xy * 9.0));
        col *= 1.0 - 0.5 * smoothstep(0.10, 0.0, min(0.72 - abs(m.x), 0.50 - abs(m.y)));
        float land = noise(m.xy * 3.3 + 2.0) - 0.45;
        col = mix(col, vec3(0.45, 0.24, 0.10), smoothstep(0.03, 0.01, abs(land)) * 0.8);
        if (land > 0.0) col *= vec3(0.80, 0.92, 0.66);
        float way = abs(m.y + 0.02 - 0.16 * sin(m.x * 4.5 + 0.6));
        if (abs(m.x) < 0.44 && fract(m.x * 11.0) < 0.55) col = mix(col, vec3(0.30, 0.10, 0.05), smoothstep(0.022, 0.012, way));
        vec2 x = m.xy - vec2(0.47, 0.10);
        col = mix(col, vec3(0.85, 0.05, 0.03), smoothstep(0.028, 0.016, min(abs(x.x + x.y), abs(x.x - x.y)) * 0.707) * step(max(abs(x.x), abs(x.y)), 0.09));
        shine = 0.05;
        thin = 0.2;
    }
    else if (id < 16.5) { col = vec3(0.55, 0.40, 0.24) * (0.6 + 0.4 * step(0.5, fract(p.y * 9.0))); }
    else if (id < 17.5) { col = vec3(0.16, 0.15, 0.16); metal = 0.7; shine = 0.8; }
    else if (id < 18.5) { glow = vec3(3.0, 1.55, 0.40); }
    else if (id < 19.5) { col = vec3(0.80, 0.22, 0.25); shine = 0.8; }
    else if (id < 21.5) { col = vec3(0.10, 0.035, 0.045) * (0.8 + 0.5 * noise(p.xy * 22.0)); thin = 0.2; shine = 0.3; }
    else if (id < 22.5) { col = abs(p.x - BIRD.x) < 0.09 ? vec3(0.85, 0.06, 0.04) : vec3(0.05, 0.25, 0.85); }
    else { col = vec3(0.05, 0.045, 0.05); shine = 1.1; hard = 60.0; }

    // the low sun is behind them on the right; the lantern and the bright sky light their faces
    vec3 l = normalize(vec3(-0.35, 0.65, 0.85));
    float sh = shadow(p + n * 0.02, l);
    float dark = clamp(map(p + n * 0.14).x / 0.14, 0.0, 1.0) * 0.6 + 0.4;
    float nl = dot(n, l);
    vec3 lc = vec3(1.0, 0.74, 0.58) * 2.1;
    vec3 light = lc * max(nl * (1.0 - thin * 0.4) + thin * 0.4, 0.0) * (0.12 + 0.88 * sh);
    light += vec3(0.30, 0.25, 0.42) * (0.95 + 0.5 * n.y) * dark;
    vec3 v = vec3(0.12, 1.68, -0.40) - p;
    float r = length(v);
    v /= r;
    light += vec3(1.0, 0.52, 0.16) * (2.2 + 0.2 * sin(u_view.y * 13.0)) * max(dot(n, v) * 0.8 + 0.2, 0.0) / (0.6 + 0.6 * r * r) * dark;
    float e = 1.0 - max(dot(n, -rd), 0.0);
    vec3 s = normalize(SUN + vec3(0.0, 0.15, 0.0));
    vec3 rim = vec3(1.0, 0.42, 0.14) * 4.0 * pow(e, 2.6) * (max(dot(n, s) + 0.35, 0.0)) * (0.5 + thin);
    vec3 gloss = lc * pow(max(dot(n, normalize(l - rd)), 0.0), hard) * sh;
    vec3 m = reflect(rd, n);
    vec3 round_about = mix(vec3(0.16, 0.07, 0.08), vec3(0.75, 0.48, 0.45), smoothstep(-0.3, 0.9, m.y)) + vec3(1.5, 0.6, 0.2) * smoothstep(0.2, 0.9, dot(m, s));
    return col * light * mix(1.0, 0.35, metal) + round_about * mix(vec3(0.02 + 0.20 * pow(e, 4.0)), col, metal) * shine * dark + gloss * shine * mix(vec3(0.3), col * 0.8, metal) + rim * mix(col, vec3(1.0), 0.3) + glow;
}
void main() {
    vec2 s = (v_uv * 2.0 - 1.0) * vec2(u_view.x, -1.0);
    s = turn(u_view.w) * s;
    vec3 ro = u_eye;
    vec3 w = normalize(u_at - ro);
    vec3 u = normalize(cross(w, vec3(0.0, 1.0, 0.0)));
    vec3 v = cross(u, w);
    vec3 rd = normalize(w * u_view.z + u * s.x + v * s.y);
    float t = 0.8;
    float id = 0.0;
    for (int i = 0; i < 100; i++) {
        vec2 h = map(ro + rd * t);
        if (h.x < 0.0011 * t) { id = h.y; break; }
        t += h.x * 0.9;
        if (t > 15.0) break;
    }
    vec3 col;
    if (id > 0.5) { vec3 p = ro + rd * t; col = shade(p, rd, id, normal(p)); }
    else col = far_away(ro, normalize(rd + vec3(0.0, 0.03 + 0.012 * sin(u_view.y * 0.7), 0.0)));
    vec3 a = vec3(0.12, 1.68, -0.70) - ro;
    col += vec3(1.0, 0.52, 0.16) * 0.55 * exp(-3.2 * length(a - rd * dot(a, rd)));
    col *= 1.10;
    col = col / (1.0 + max(max(col.r, col.g), col.b) * 0.35);
    col = pow(max(col, 0.0), vec3(0.50));
    col *= 1.0 - 0.45 * dot(v_uv - 0.5, v_uv - 0.5);
    gl_FragColor = vec4(col + (hash(v_uv * 917.0 + fract(u_view.y)) - 0.5) / 255.0, 1.0);
}
