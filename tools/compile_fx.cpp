// Build-time front end to the April 2007 D3DX9 effect compiler.
// The DLL is loaded from the absolute path checked by shaders.py.
#include <stdio.h>
#include <string.h>
#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

typedef HRESULT (WINAPI *CreateCompiler)(
    LPCSTR, UINT, const D3DXMACRO*, ID3DXInclude*, DWORD, ID3DXEffectCompiler**, ID3DXBuffer**);

static void PrintMessages(ID3DXBuffer* messages) {
    if (messages) {
        fprintf(stderr, "%s\n", static_cast<const char*>(messages->GetBufferPointer()));
        messages->Release();
    }
}

typedef HRESULT (WINAPI *AssembleShader)(
    LPCSTR, UINT, const D3DXMACRO*, ID3DXInclude*, DWORD, ID3DXBuffer**, ID3DXBuffer**);

static HRESULT CompileEffect(CreateCompiler create, const char* text, UINT size,
                             ID3DXBuffer** effect) {
    ID3DXEffectCompiler* compiler = 0;
    ID3DXBuffer* messages = 0;
    HRESULT hr = create(text, size, 0, 0, 0, &compiler, &messages);
    PrintMessages(messages);
    if (SUCCEEDED(hr)) {
        messages = 0;
        hr = compiler->CompileEffect(0, effect, &messages);
        PrintMessages(messages);
        compiler->Release();
    }
    return hr;
}

static bool CompileFile(CreateCompiler create, AssembleShader assemble,
                        const char* source, const char* destination) {
    FILE* input = fopen(source, "rb");
    if (!input) {
        return false;
    }
    fseek(input, 0, SEEK_END);
    const long size = ftell(input);
    if (size <= 0 || fseek(input, 0, SEEK_SET)) {
        fclose(input);
        return false;
    }
    char* text = new char[size + 1];
    const size_t length = fread(text, 1, size, input);
    fclose(input);
    if (length != static_cast<size_t>(size)) {
        delete[] text;
        return false;
    }
    text[size] = 0;
    ID3DXBuffer* effect = 0;
    const char* extension = strrchr(source, '.');
    HRESULT hr;
    if (extension && !strcmp(extension, ".psh")) {
        ID3DXBuffer* messages = 0;
        hr = assemble(text, size, 0, 0, 0, &effect, &messages);
        PrintMessages(messages);
    } else {
        hr = CompileEffect(create, text, size, &effect);
    }
    delete[] text;
    if (FAILED(hr)) {
        return false;
    }
    FILE* output = fopen(destination, "wb");
    bool saved = false;
    if (output) {
        const DWORD bytes = effect->GetBufferSize();
        const size_t written = fwrite(effect->GetBufferPointer(), 1, bytes, output);
        saved = fclose(output) == 0 && written == bytes;
    }
    effect->Release();
    return saved;
}

int main(int argc, char** argv) {
    if (argc < 4 || argc % 2) {
        return 2;
    }
    HMODULE library = LoadLibraryA(argv[1]);
    if (!library) {
        fprintf(stderr, "Unable to load %s (error %lu)\n", argv[1], GetLastError());
        return 1;
    }
    CreateCompiler create = reinterpret_cast<CreateCompiler>(
        GetProcAddress(library, "D3DXCreateEffectCompiler"));
    AssembleShader assemble = reinterpret_cast<AssembleShader>(
        GetProcAddress(library, "D3DXAssembleShader"));
    if (!create || !assemble) {
        return 1;
    }
    for (int i = 2; i < argc; i += 2) {
        if (!CompileFile(create, assemble, argv[i], argv[i + 1])) {
            fprintf(stderr, "Effect compilation failed for %s\n", argv[i]);
            return 1;
        }
    }
    FreeLibrary(library);
    return 0;
}
