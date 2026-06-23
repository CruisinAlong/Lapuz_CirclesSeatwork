cbuffer ConstantBuffer : register(b0)
{
    row_major float4x4 world;
    row_major float4x4 view;
    row_major float4x4 projection;
    float time;
    float3 padding;

    // viewport (pixels) + circle params (pixels)
    float viewport_width;
    float viewport_height;
    float circle_x;
    float circle_y;
    float circle_radius;
};

struct PS_INPUT
{
    float4 position : SV_POSITION; 
    float3 color0 : COLOR;
    float3 color1 : COLOR1;
};

float4 psmain(PS_INPUT input) : SV_Target
{
    float2 p = input.position.xy;
    float2 p_pixels;


    if (abs(p.x) <= 1.5 && abs(p.y) <= 1.5)
    {
        float2 ndc = p;
        float2 uv = (ndc + float2(1.0, 1.0)) * 0.5; 
        p_pixels = uv * float2(viewport_width, viewport_height);
    }
    else
    {

        p_pixels = p;
    }

    float2 center = float2(circle_x, circle_y);
    float distSq = dot(p_pixels - center, p_pixels - center);

    if (distSq <= circle_radius * circle_radius)
    {
        return float4(1.0f, 1.0f, 1.0f, 1.0f);
    }
    return float4(0.0f, 0.0f, 0.0f, 1.0f);
}