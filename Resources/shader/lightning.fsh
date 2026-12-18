varying vec4 v_fragmentColor;
varying vec2 v_texCoord;

vec4 v_custom = vec4(2.0f, 2.0f, 1.0f); // x不透明度 y缩放 z不同步因子



float hash(float n)
{
    return fract(sin(n) * 43758.5453123);
}

float noise(float x)
{
    float i = floor(x);
    float f = fract(x);
    float u = f * f * (3.0 - 2.0 * f);
    return mix(hash(i), hash(i + 1.0), u);
}

float fbm(float x, float t)
{
    float v = 0.0;
    float a = 0.5;
    float shift = t;
    for (int i = 0; i < 5; i++)
    {
        v += a * noise(x + shift);
        x *= 2.0;
        shift *= 1.5;
        a *= 0.5;
    }
    return v;
}

float lightning(vec2 uv, float time, float offset, float speed, float intensity, float sx)
{
    float t = time * speed + offset;
    float pin = uv.x * (1.0 - uv.x) * 4.0;
    float displacement = fbm(uv.x * 6.0 + offset * 10.0, t * 2.0) - 0.5;
    displacement += 0.3 * (fbm(uv.x * 12.0 + offset * 20.0, t * 3.0) - 0.5);
    float amp = 0.4 * min(sx, 2.5);
    float boltY = clamp(0.5 + displacement * amp * pin, 0.02, 0.98);

    float dist = abs(uv.y - boltY);

    float core = intensity * 0.008 / (dist + 0.005) * exp(-dist * 8.0);
    float glow = intensity * 0.15 * exp(-dist * 12.0);

    float flicker = 0.7 + 0.3 * sin(t * 15.0 + uv.x * 20.0);
    float pulse = 0.8 + 0.2 * sin(t * 3.0);

    return (core + glow) * flicker * pulse;
}

float branch(vec2 uv, float time, float startX, float startY, float angle, float len, float intensity)
{
    float t = time * 2.5;
    vec2 dir = vec2(cos(angle), sin(angle));
    float proj = dot(uv - vec2(startX, startY), dir);
    proj = clamp(proj, 0.0, len);
    vec2 closest = vec2(startX, startY) + dir * proj;

    float displacement = fbm(proj * 15.0 + startX * 7.0, t * 2.0) - 0.5;
    closest += vec2(-dir.y, dir.x) * displacement * 0.05;

    float dist = length(uv - closest);
    float fade = 1.0 - proj / len;
    float core = intensity * 0.004 / (dist + 0.004) * fade * exp(-dist * 10.0);
    float glow = intensity * 0.08 * fade * exp(-dist * 15.0);

    float flicker = 0.5 + 0.5 * sin(t * 20.0 + proj * 30.0);
    return (core + glow * 0.4) * flicker;
}

void main()
{
    vec2 uv = v_texCoord;
    float time = -CC_Time[1];
    float phase = v_custom.z;
    float opacity = v_custom.x;
    if (opacity < 0.01) opacity = 1.0;
    float xScale = v_custom.y;
    if (xScale < 0.01) xScale = 1.0;

    vec3 boltColor1 = vec3(0.5, 0.6, 1.0);
    vec3 boltColor2 = vec3(0.7, 0.4, 1.0);
    vec3 coreColor  = vec3(0.9, 0.95, 1.0);

    float bolt1 = lightning(uv, time, 0.0 + phase, 1.2, 1.0, xScale);
    float bolt2 = lightning(uv, time, 3.7 + phase, 0.9, 0.6, xScale);
    float bolt3 = lightning(uv, time, 7.1 + phase, 1.5, 0.4, xScale);

    float b1 = 0.0;
    float b2 = 0.0;
    float seed = floor(time * 2.0) + phase * 13.7;
    for (int i = 0; i < 3; i++)
    {
        float fi = float(i);
        float bx = hash(seed + fi * 13.0) * 0.6 + 0.2;
        float boltY = 0.5 + (fbm(bx * 6.0, time * 2.4) - 0.5) * 0.4 * min(xScale, 2.5);
        float angle = hash(seed + fi * 7.0 + 100.0) * 1.6 - 0.8;
        float brLen = 0.08 + hash(seed + fi * 3.0 + 50.0) * 0.12;
        b1 += branch(uv, time, bx, boltY, angle + 1.0, brLen, 0.6);
        b2 += branch(uv, time, bx, boltY, angle - 0.5, brLen * 0.7, 0.4);
    }

    vec3 color = vec3(0.0);
    color += coreColor * bolt1 * 0.5;
    color += boltColor1 * bolt1 * 0.8;
    color += boltColor2 * bolt2 * 0.6;
    color += boltColor1 * bolt3 * 0.4;
    color += boltColor1 * b1;
    color += boltColor2 * b2;

    color = 1.0 - exp(-color * 1.5);

    float brightness = max(color.r, max(color.g, color.b));
    float brightCut = smoothstep(0.01, 0.05, brightness);
    float xFade = smoothstep(0.0, 0.06, uv.x) * smoothstep(0.0, 0.06, 1.0 - uv.x);

    gl_FragColor = vec4(color * brightCut * xFade * opacity, 0.0);
}
