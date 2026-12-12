#include <metal_stdlib>
using namespace metal;
struct Geo {
    float4 p, n;
};
struct Copy {
    float4 px, py, pz, data;
};
struct Uni {
    float4x4 mvp, lightMap;
    float4 eye, sun, size, params;
};
struct Hit {
    float4 clip [[position]];
    float3 p;
    float3 n;
    float3 albedo;
    float3 misc [[flat]];
};
enum Kind {
    Flat,
    Asphalt,
    Curb,
    Walk,
    Plaster,
    Brick,
    Window,
    Roofing,
    Foliage,
    Alloy,
    Lacquer,
    CarWindow,
    Chrome,
    Rear,
    Lamp,
    Head,
    Amber,
    Mark,
    Stripe,
    Latex,
    Tire,
    Neon,
    Steel,
    Solar,
    Door,
    Vapour
};
float3 rgb(float c) {
    uint b = uint(c + .01f);
    return float3((b >> 16u) & 255u, (b >> 8u) & 255u, b & 255u) / 255.f;
}
float hash(float2 p) {
    float3 a = fract(p.xyx * .1031f);
    a += dot(a, a.yzx + 33.33f);
    return fract((a.x + a.y) * a.z);
}
float nse(float2 p) {
    float2 q = floor(p), f = fract(p);
    f = f * f * (3 - 2 * f);
    return mix(mix(hash(q), hash(q + float2(1, 0)), f.x),
               mix(hash(q + float2(0, 1)), hash(q + 1), f.x), f.y);
}
float3 world(float4 p, Copy m) {
    p.w = 1;
    return float3(dot(p, m.px), dot(p, m.py), dot(p, m.pz));
}
vertex float4 shadow(uint id [[vertex_id]], uint j [[instance_id]],
                     device const Geo* g [[buffer(0)]], device const Copy* copies [[buffer(1)]],
                     constant Uni& u [[buffer(2)]]) {
    return u.lightMap * float4(world(g[id].p, copies[j]), 1);
}
vertex Hit geom(uint v [[vertex_id]], uint j [[instance_id]], device const Geo* g [[buffer(0)]],
                device const Copy* copies [[buffer(1)]], constant Uni& u [[buffer(2)]]) {
    Copy m = copies[j];
    Geo a = g[v];
    Hit h;
    h.p = world(a.p, m);
    h.clip = u.mvp * float4(h.p, 1);
    h.n = float3(dot(a.n.xyz, m.px.xyz), dot(a.n.xyz, m.py.xyz), dot(a.n.xyz, m.pz.xyz));
    uint material = uint(a.n.w);
    h.albedo = rgb((material == Lacquer || material == Latex) ? m.data.x : a.p.w);
    h.misc = float3(a.n.w, m.data.y, m.data.w);
    return h;
}
float shadowShade(depth2d<float> map, float3 pos, float3 norm, constant Uni& u) {
    constexpr sampler samp(coord::normalized, filter::linear, address::clamp_to_edge,
                           compare_func::less_equal);
    float3 ndc = (u.lightMap * float4(pos + norm * (.018f + u.params.y * .12f), 1)).xyz;
    float2 xy = .5f + ndc.xy * float2(.5f, -.5f);
    float edge = max(abs(ndc.x), abs(ndc.y));
    float shade = 0;
    for (int i = 0; i < 9; i++) {
        float2 p = float2(i % 3 - 1, i / 3 - 1);
        shade += map.sample_compare(samp, xy + p * .92f / u.size.z, ndc.z - u.size.w);
    }
    return mix(shade / 9.f, 1.f, smoothstep(.95f, 1.f, edge));
}
float grid(float v, float band) {
    float w = max(.003f, fwidth(v));
    return clamp(1 - (min(fract(v), 1 - fract(v)) - band) / w, 0.f, 1.f) *
           (1 - smoothstep(.16f, 1.1f, w));
}
float3 reflection(float3 eye, float3 p, float3 n) {
    float3 r = reflect(-eye, n);
    float2 uv = float2(r.x * .9f + r.y * 1.37f, r.z) * 5 + p.xy * .057f + p.z * .023f;
    float skyline = hash(floor(float2(uv.x * 1.47f, 3)));
    float wall = 1 - smoothstep(.46f, .65f, r.z + skyline * .35f);
    float panes = step(.1f, fract(uv.x * 5.6f)) * step(.113f, fract(uv.y * 6.17f));
    float3 buildings =
        mix(float3(.073f, .096f, .114f), float3(.6f, .574f, .54f), skyline) * (.68f + .29f * panes);
    return mix(mix(float3(.99f, .96f, .897f), float3(.449f, .677f, .878f), saturate(r.z)),
               buildings, wall);
}
fragment half4 surface(Hit h [[stage_in]], constant Uni& u [[buffer(2)]],
                       depth2d<float> map [[texture(0)]]) {
    float3 p = h.p, n = normalize(h.n), eye = normalize(u.eye.xyz - p);
    if (dot(eye, n) < 0)
        n = -n;
    float3 alb = h.albedo;
    uint k = uint(h.misc.x + .2f);
    float3 sun = u.sun.xyz;
    float2 uv = abs(n.z) > .48f ? p.xy : float2(abs(n.x) > .5f ? p.y : p.x, p.z);
    float3 em = 0;
    float gloss = 0, spec = 0;
    float sky = (n.z + 1) * .5;
    float shade = shadowShade(map, p, n, u);
    float ndl = max(0.f, dot(sun, n));
    float pixel = max(length(dfdx(uv)), length(dfdy(uv)));
    if (k == Asphalt || k == Mark || k == Stripe) {
        float coarse = nse(p.xy * .412f), ft = nse(p.xy * 2.4f);
        float grain = hash(floor(p.xy * 31)) * max(.13f, 1 - smoothstep(.024f, .225f, pixel));
        float dist = abs(p.x);
        float street = min(min(abs(p.y - 79.377f), abs(p.y - 157.879f)),
                           min(abs(p.y - 236.326f), min(abs(p.y), abs(p.y - 315.153f))));
        float line = abs(fract((dist < 10.27f ? p.x : street) / 3.3f) - .5f) * 3.3f;
        float wheel = 1 - smoothstep(.02f, .45f, abs(line - .811f));
        if (k == Asphalt) {
            alb *= .935f + .231f * coarse + .107f * ft + .094f * grain - .117f * wheel;
            if (dist < 10 && street > 5.33f)
                alb *= mix(1.f, .64f, smoothstep(8.3f, 10.4f, dist));
            if (street < 5.2f && dist > 11.f)
                alb *= .89f;
            float lines = nse(p.xy * .47f + 4) + .152f * ft;
            float seam = (1 - smoothstep(.002f, .026f, abs(lines - .52f))) *
                         smoothstep(.34f, .72f, nse(p.xy * .244f + 55.f));
            alb *= 1 - .144f * seam;
            spec = .021f + .11f * pow(coarse, 5.f);
            float patch = nse(p.xy * .091f + 21);
            alb = mix(alb, alb * float3(.77f, .79f, .802f), smoothstep(.56f, .89f, patch));
        } else {
            alb *= .76f + .219f * coarse + .139f * grain;
            alb = mix(alb, float3(.395f, .395f, .35f), smoothstep(.67f, .855f, ft) * .256f);
        }
    } else if (k == Walk || k == Roofing || k == Brick || k == Plaster || k == Curb) {
        float2 q = uv / (k == Walk ? 1.58f : 2.15f);
        if (k == Brick) {
            q = uv * float2(2.614f, 5.72f);
            q.x += floor(q.y) * .5f;
            alb *= .935f + .13f * hash(floor(q));
        }
        if (k != Plaster) {
            float edge = max(grid(q.x, .007f), grid(q.y, .006f));
            alb *= 1 - (k == Brick ? .123f : k == Roofing ? .103f : .25f) * edge;
        }
        alb *= .858f + .183f * nse(uv * .878f) + .092f * hash(floor(uv * 10));
        if (k == Walk)
            alb *= .97f + .07f * hash(floor(q));
    } else if (k == Window) {
        float2 tile = uv * float2(.729f, .324f);
        float id = hash(floor(tile));
        float3 skyref = reflection(eye, p, n);
        alb = mix(alb, skyref, .28f + .22f * id);
        alb *= .72f + .49f * id;
        if (id > .934f)
            alb = mix(alb, float3(.954f, .747f, .51f), .486f);
        float gl = max(grid(tile.x, .023f), grid(tile.y, .027f));
        alb = mix(alb, float3(.157f, .165f, .17f), gl * .78f);
        spec = .286f;
    } else if (k == Foliage) {
        alb *= .79f + hash(floor((p.xy + p.z * .677f) * 9.f)) * .37f;
        ndl = .266f + max(0.f, n.z * .18f + .6f * dot(sun, n));
    } else if (k == CarWindow) {
        float fres = pow(1.f - saturate(dot(eye, n)), 3.f);
        alb = mix(alb, reflection(eye, p, n), .219f + .44f * fres);
        spec = .695f;
        gloss = .22f;
    } else if (k == Chrome || k == Alloy || k == Lacquer || k == Steel) {
        float fres = pow(1.f - saturate(dot(eye, n)), 3.f);
        if (k == Lacquer || k == Chrome)
            alb = mix(alb, reflection(eye, p, n), .048f + .276f * fres);
        gloss = k == Chrome ? .22f : k == Lacquer ? .09f : .013f;
        spec = k == Lacquer ? .595f : k == Steel ? .10f : .42f;
    } else if (k == Rear)
        em = alb * float3(1.83f, .423f, .064f) * (.046f + h.misc.y * 1.93f);
    else if (k == Head)
        em = alb * .721f;
    else if (k == Neon)
        em = alb * 2.4f;
    else if (k == Lamp)
        em = alb * .472f;
    float3 amb =
        mix(float3(.396f, .385f, .383f), float3(.57f, .694f, .805f), sky) * (.93f + .07f * shade);
    float3 direct = float3(.716f, .555f, .341f) * (shade * ndl);
    float3 col = alb * (amb + direct);
    if (spec > 0) {
        float mir = pow(max(0.f, dot(normalize(eye + sun), n)), k == Asphalt ? 17.f : 76.f);
        col += shade * mir * spec * float3(2.1f, 1.84f, 1.63f);
        col += gloss * reflection(eye, p, n) * mix(.889f, .626f, shade);
    }
    col += em;
    float haze = 1 - exp(-.000282f * max(0.f, length(p - u.eye.xyz) - 38));
    col = mix(col, float3(.72f, .82f, .86f), haze);
    return half4(half3(col), half(1 / h.clip.w));
}
struct Corner {
    float4 p [[position]];
    float2 uv;
};
vertex Corner full(uint id [[vertex_id]]) {
    float2 uv = float2((id << 1) & 2, id & 2);
    return {float4(uv * float2(2, -2) + float2(-1, 1), 0, 1), uv};
}
fragment half4 finish(Corner pix [[stage_in]], constant Uni& u [[buffer(2)]],
                      texture2d<half> tex [[texture(0)]]) {
    constexpr sampler samp(coord::normalized, address::clamp_to_edge, filter::linear);
    float2 uv = pix.uv, pixel = 1.f / u.size.xy;
    float4 cent = float4(tex.sample(samp, uv));
    float d = cent.w;
    float distLens = abs(uv.y - .495f) * 2;
    float defocus = pow(smoothstep(.48f, 1.21f, distLens), 1.71f);
    float bokeh =
        min(5.9f, defocus * 4.5f +
                      min(3.f, smoothstep(.22f, .75f, abs(u.eye.w - d) / max(d, 8.f)) * 2.23f)) *
        u.params.z;
    float f = u.params.x / max(1.f, d);
    float obsc = 0, weight = 0;
    float3 col = cent.rgb, bloom = 0;
    float bright = 0;
    for (int i = 0; i < 20; i++) {
        float s = (float(i) + .5f) / 20.f;
        float2 dir = float2(cos(i * 2.39996f), sin(i * 2.39996f));
        float2 radius = pixel * dir;
        float4 occluder = float4(tex.sample(samp, uv + radius * (1.25f + s * min(25.f, f * 1.4f))));
        float dz = d - occluder.w;
        float occlusion = smoothstep(.029f + 1.85f / max(1.f, f), .485f + 2.21f / max(1.f, f), dz);
        obsc += occlusion * (1 - smoothstep(1.5f, 5.3f, dz));
        float3 g = float3(tex.sample(samp, uv + radius * (.25f + s * 6.35f)).xyz);
        bloom += max(float3(0), g - 1.f);
        if (bokeh > .22f)
            col += float3(tex.sample(samp, uv + radius * (bokeh * sqrt(s))).rgb);
    }
    if (bokeh > .22f)
        col /= 21;
    col *= 1 - min(.421f, obsc * .040f);
    col += bloom * .064f;
    // Gentle highlight rolloff, warm sunlight, cool shadow toe.
    col *= u.params.w;
    col = select(col, .809f + .191f * (1 - exp(-max(0.f, col - .809f) * 5.25f)), col > .809f);
    col = (col - .395f) * 1.084f + .394f;
    float luma = dot(col, float3(.2126f, .7152f, .0722f));
    col = mix(float3(luma), col, 1.064f);
    col += float3(-.001f, .006f, .015f) * (1 - smoothstep(.06f, .57f, luma));
    float2 q = uv - .5f;
    col *= 1 - .263f * dot(q, q);
    col += (hash(floor(pix.p.xy)) - .5f) * .009f;
    return half4(half3(col), 1);
}
