#version 460 core

in vec2 v_UV;

layout (location = 0) out vec4 f_Color;

uniform sampler2D uTexture;
uniform vec2 u_UVOffset;
uniform vec2 u_UVScale;
uniform float u_Time;

float sampleFrameAlpha(vec2 uv)
{
    vec2 frameMin = u_UVOffset;
    vec2 frameMax = u_UVOffset + u_UVScale;
    // Clamp to the active sprite frame so neighboring atlas frames don't bleed in
    if (uv.x < frameMin.x || uv.x > frameMax.x || uv.y < frameMin.y || uv.y > frameMax.y)
    {
        return 0.0;
    }
    return texture(uTexture, uv).a;
}

void main()
{
    vec4 texColor = texture(uTexture, v_UV);

    // Local UV inside the current sprite frame (0..1)
    vec2 localUV = (v_UV - u_UVOffset) / max(u_UVScale, vec2(0.0001));

    // Animated pulse & color shift between arcane cyan and violet
    float pulse = 0.55 + 0.45 * sin(u_Time * 3.5);
    vec3 glowCyan = vec3(0.20, 0.90, 1.00);
    vec3 glowViolet = vec3(0.72, 0.30, 1.00);
    vec3 auraColor = mix(glowCyan, glowViolet, 0.5 + 0.5 * sin(u_Time * 1.8));

    // Pixel step in full atlas UV space for a crisp ~1.5px outline
    vec2 texel = (1.5 / vec2(textureSize(uTexture, 0)));

    if (texColor.a < 0.1)
    {
        float maxNeighbor = 0.0;
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2( texel.x, 0.0)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2(-texel.x, 0.0)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2(0.0,  texel.y)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2(0.0, -texel.y)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2( texel.x,  texel.y)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2(-texel.x,  texel.y)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2( texel.x, -texel.y)));
        maxNeighbor = max(maxNeighbor, sampleFrameAlpha(v_UV + vec2(-texel.x, -texel.y)));

        if (maxNeighbor > 0.1)
        {
            f_Color = vec4(auraColor * (0.85 + 0.35 * pulse), 0.75 + 0.25 * pulse);
            return;
        }
        discard;
    }

    // Subtle animated diagonal energy sheen across the sprite
    float sweep = fract((localUV.x * 0.7 + localUV.y * 0.5) - u_Time * 0.55);
    float shimmer = smoothstep(0.42, 0.50, sweep) * (1.0 - smoothstep(0.50, 0.58, sweep));

    // Faint arcane rim tint + shimmer highlight
    vec3 color = mix(texColor.rgb, auraColor, shimmer * 0.55 + pulse * 0.08);
    f_Color = vec4(color, texColor.a);
}

