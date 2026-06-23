struct VS_INPUT
{
    float3 position : POSITION;
    float3 color0 : COLOR;
    float3 color1 : COLOR1;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float3 color0 : COLOR;
    float3 color1 : COLOR1;
};

VS_OUTPUT vsmain(VS_INPUT input)
{
    VS_OUTPUT output;

    output.position = float4(input.position, 1.0f);
    output.color0 = input.color0;
    output.color1 = input.color1;
    return output;
}