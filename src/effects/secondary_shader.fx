// In the single-texture passes, the selected pixels use opaque black.
float4 v4Arg0;

// Pixel shader programs are in secondary_shader/, named after these parameters.
pixelshader pshaderEx0Limit;
pixelshader pshaderEx0MaskLimit;
pixelshader pshaderEx0DPLimit;

// The name and numbered passes are part of the effect interface.
technique SampleTexhnique {
    pass P0 {
        PixelShader = <pshaderEx0Limit>;
    }
    pass P1 {
        PixelShader = <pshaderEx0MaskLimit>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
    pass P2 {
        PixelShader = <pshaderEx0DPLimit>;
        PixelShaderConstant1[0] = (v4Arg0);
    }
}
