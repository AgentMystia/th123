float4 v4Arg0;
float4 v4Arg1;
float width;
float height;
float x;
float y;

struct RegionInput {
    float4 pos : POSITION;
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
};

struct RegionOutput {
    float4 pos : POSITION;
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
    float2 mask : TEXCOORD1;
};

// Map the 640 by 480 playfield to clip space. The second UV selects
// a subrectangle of the 256 by 256 texture. D3DX can evaluate its origin
// before drawing and leave only the per-vertex products to vs_1_1.
RegionOutput ProjectRegion(RegionInput vertex) {
    RegionOutput result;
    result.pos.x = vertex.pos.x / 320 - 1;
    result.pos.y = 1 - vertex.pos.y / 240;
    result.pos.zw = vertex.pos.zw;
    result.color = vertex.color;
    result.uv = vertex.uv;
    result.mask.x = x / 256 + vertex.uv.x * width / 256;
    result.mask.y = y / 256 + vertex.uv.y * height / 256;
    return result;
}

// Pixel shader programs are in sprite_shader/, named after these parameters.
pixelshader pshaderMask;
pixelshader pshaderFlash;
pixelshader pshaderDP;
pixelshader pshaderDPFlash;

// The dot product chooses between the base texture and the region.
// ps_1_1 issues paired RGB and alpha operations in the same slot.
pixelshader pshaderEx0;
pixelshader pshaderEx0Mask;
pixelshader pshaderEx0DP;

// The name and numbered passes are part of the effect interface.
technique SampleTexhnique {
    pass P0 {
        PixelShader = <pshaderMask>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
    pass P1 {
        PixelShader = <pshaderFlash>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
    pass P2 {
        PixelShader = <pshaderDP>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
    pass P3 {
        PixelShader = <pshaderDPFlash>;
        PixelShaderConstant1[0] = (v4Arg0);
        PixelShaderConstant2[1] = (v4Arg1);
    }
    pass P4 {
        VertexShader = compile vs_1_1 ProjectRegion();
        PixelShader = <pshaderEx0>;
    }
    pass P5 {
        VertexShader = compile vs_1_1 ProjectRegion();
        PixelShader = <pshaderEx0Mask>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
    pass P6 {
        VertexShader = compile vs_1_1 ProjectRegion();
        PixelShader = <pshaderEx0DP>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
}
