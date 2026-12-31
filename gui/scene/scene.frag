#version 440
precision highp float;

// The one shader every theme is drawn with. A theme gives it colours,
// amounts and an eye; it never brings a shader of its own.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float uTime;
    float uLid;        // 1 open, 0 shut
    float uAspect;     // the picture's width / height
    float uRadius;     // of the eye, in picture heights
    float uFog;
    float uRain;
    float uBeam;
    float uFlicker;
    float uRipple;
    float uDrones;     // how many
    float uSparks;     // how many
    vec2 uCrop;        // part of the picture the screen shows
    vec2 uLean;        // how far the view leans
    vec2 uEye;
    vec2 uLook;        // where the eye looks
    vec4 uGlowColour;
    vec4 uBeamColour;
    vec4 uSparkColour;
    vec4 uFogColour;
    vec4 uFogEyeColour;
    vec4 uRainColour;
    vec4 uDroneColour1;
    vec4 uDroneColour2;
    vec3 uLampAxis;    // tells lamps in the glow's colour from the rest
};

layout(binding = 1) uniform sampler2D scenePicture;
layout(binding = 2) uniform sampler2D depthPicture;

float hash(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3. - 2. * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

float cloud(vec2 p) {
    float a = .5, s = 0.;
    for (int i = 0; i < 4; i++) {
        s += a * noise(p);
        p = p * 2.03 + vec2(3.1, 1.7);
        a *= .5;
    }
    return s;
}

// Black is nearest, white farthest; the square gives the near things room.
float depthAt(vec2 p) {
    float q = texture(depthPicture, p).r;
    return q * q * 4000.;
}

void main() {
    vec2 v = qt_TexCoord0;
    float t = uTime;
    vec2 p = .5 + (v - .5) * uCrop;

    // Near things move more than far ones.
    float d = depthAt(p);
    p += uLean * .0105 * clamp(330. / max(d, 60.), 0., 1.7);
    d = depthAt(p);
    p.y = clamp(p.y, .001, .999);

    // Wet ground along the lower edge.
    float ground = smoothstep(.80, .97, p.y) * step(d, 1200.);
    if (uRipple > 0. && ground > 0.) {
        float wet = 1. - smoothstep(.10, .30, dot(texture(scenePicture, p).rgb, vec3(.333)) - .18);
        p.x += uRipple * ground * wet * .0011 * sin(p.y * 260. + t * 1.7 + 3. * noise(p * 30.));
    }

    vec2 e = (p - uEye) * vec2(uAspect, 1.);
    float r = length(e);
    float R = uRadius;
    float iris = 1. - smoothstep(R * .30, R * .56, r);
    p -= uLook * iris * .0085;

    vec3 col = texture(scenePicture, p).rgb;

    // Lamps far from the eye flicker now and then.
    float hot = smoothstep(.12, .34, dot(col, uLampAxis));
    float away = smoothstep(R * 1.9, R * 2.6, r) * step(p.y, .82);
    if (uFlicker * hot * away > 0.) {
        float pick = hash(floor(p * vec2(96., 54.)));
        col *= 1. - uFlicker * hot * away * step(.62, pick)
                  * (.55 * step(.72, noise(vec2(t * (1.2 + 3. * pick), pick * 90.))));
    }

    // The eye: a breathing glow, and lids that shut.
    float inside = 1. - smoothstep(R * .62, R * .74, r);
    float breath = .5 + .5 * sin(t * .9);
    col += uGlowColour.rgb * (exp(-r * r / .0022) * (.05 + .10 * breath)
                            + exp(-r / .13) * (.05 + .055 * breath));
    if (inside > 0.) {
        float gap = R * .72 * uLid;
        float shut = smoothstep(gap - .004, gap + .002, abs(e.y + .10 * e.x * e.x / R));
        col = mix(col, vec3(.05, .045, .042) * (1. + 1.2 * noise(e * vec2(60., 340.))), inside * shut);
        float rim = smoothstep(.006, .0, abs(abs(e.y) - gap)) * inside * step(uLid, .97);
        col += uGlowColour.rgb * rim * .9;
    }

    float far = smoothstep(120., 1500., d);
    float drift = (uFog > 0. || uBeam > 0.) ? cloud(p * vec2(6., 15.) + vec2(-t * .052, 3. + t * .006)) : 0.;

    if (uFog > 0.) {
        float bank = cloud(p * vec2(3.2, 8.) + vec2(t * .030, t * .004));
        float low = smoothstep(.42, .80, p.y) * (1. - smoothstep(.86, 1., p.y));
        float fog = clamp((bank * .75 + drift * .5 - .42) * 1.9, 0., 1.)
                  * (.16 + .44 * low + .30 * far) * uFog;
        vec3 tint = mix(uFogColour.rgb, uFogEyeColour.rgb, exp(-r * 4.2) * .75) * .72;
        col = mix(col, tint, clamp(fog, 0., .85) * .72);
    }

    if (uBeam > 0.) {
        float a = atan(e.y, e.x), beam = 0.;
        for (int i = 0; i < 2; i++) {
            float q = t * .11 + float(i) * 3.14159;
            float away2 = abs(mod(a - q + 3.14159, 6.28318) - 3.14159);
            beam += smoothstep(.085, .0, away2);
        }
        col += uBeamColour.rgb * uBeam * beam * exp(-r * 2.1) * smoothstep(R, R * 1.6, r)
             * (.10 + .30 * drift) * (.75 + .5 * far);
    }

    // Drones: lights that cross the sky behind whatever is nearer.
    for (int i = 0; i < 12; i++) {
        float k = float(i);
        if (k >= uDrones) break;
        float s = fract(t * (.012 + .007 * hash(vec2(k, 2.))) + hash(vec2(k, 7.)));
        float dir = mod(k, 2.) * 2. - 1.;
        vec2 q = vec2(dir > 0. ? s * 1.3 - .15 : 1.15 - s * 1.3,
                      .10 + .42 * hash(vec2(k, 4.)) + .012 * sin(t * .5 + k));
        float distance = 420. + 900. * hash(vec2(k, 9.));
        vec2 u = (p - q) * vec2(uAspect, 1.);
        // Too far to add even one step of brightness: skip the costly part.
        if (abs(u.y) > .035 || abs(u.x) > .11 || distance > d) continue;
        float trail = smoothstep(.0, -.055, u.x * dir) * smoothstep(-.10, -.0, u.x * dir) * exp(-u.y * u.y * 160000.);
        float spot = exp(-dot(u, u) * 90000.) * 1.6 + exp(-dot(u, u) * 6000.) * .22;
        vec3 colour = mod(k, 3.) < 1. ? uDroneColour1.rgb : uDroneColour2.rgb;
        col += colour * (spot * (.55 + .45 * step(.5, fract(t * .8 + k * .37))) + trail * .35);
    }

    // Sparks rising from the eye, and only there.
    bool nearSparks = abs(e.x) < .15 && e.y > -.31 && e.y < .07;
    for (int i = 0; i < 24; i++) {
        float k = float(i);
        if (!nearSparks || k >= uSparks) break;
        float s = fract(t * (.05 + .05 * hash(vec2(k, 1.))) + hash(vec2(k, 3.)));
        vec2 u = e - vec2((hash(vec2(k, 5.)) - .5) * .20 + .03 * sin(t + k), .05 - s * .34);
        col += uSparkColour.rgb * exp(-dot(u, u) * 260000.) * (1. - s) * 1.2;
    }

    if (uRain > 0.) {
        vec2 rp = v * vec2(150., 9.) + vec2(v.y * 9., t * -7.);
        float rn = hash(floor(rp));
        float rx = fract(rp.x) - .5, ry = fract(rp.y + rn);
        col += uRainColour.rgb * uRain * step(.90, rn) * smoothstep(.10, .0, abs(rx))
             * smoothstep(0., .5, ry) * smoothstep(1., .6, ry) * .085;
    }

    // Fine grain, so slow fog shows no bands.
    col += (hash(v * 900. + fract(t)) - .5) * .018;
    fragColor = vec4(clamp(col, 0., 1.), 1.) * qt_Opacity;
}
