// Each overlay texture has its own color multiplier.
// The RGB sum is halved before applying the vertex color.
texture Tex0;
float4 v4Arg0;
float4 v4Arg1;

// Pixel shader programs are in background_blend/, named after these parameters.
pixelshader pshaderBlend;

sampler s0 = sampler_state { Texture = <Tex0>; };

// The name and numbered passes are part of the effect interface.
technique SampleTexhnique {
    pass P0 {
        PixelShader = <pshaderBlend>;
        PixelShaderConstant1[0] = (v4Arg0);
        PixelShaderConstant1[1] = (v4Arg1);
    }
}
