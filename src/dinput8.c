/* dinput8.dll: o jogo carrega este arquivo da pasta dele. Tudo do DirectInput e'
 * repassado pra dinput8.dll do sistema; de resto, so' liga a camera (camera.c). */
#include "camera.c"

static HMODULE real = NULL;
static FARPROC do_sistema(const char *nome)
{
    if (!real) {
        char c[MAX_PATH + 16]; const char *f = "\\dinput8.dll"; UINT n = GetSystemDirectoryA(c, MAX_PATH); int i;
        if (!n || n >= MAX_PATH) return NULL;
        for (i = 0; f[i]; i++) c[n + i] = f[i];
        c[n + i] = 0;
        real = LoadLibraryA(c);
    }
    return real ? GetProcAddress(real, nome) : NULL;
}
HRESULT WINAPI DirectInput8Create(HINSTANCE h, DWORD ver, REFIID riid, LPVOID *out, LPUNKNOWN unk)
{
    HRESULT (WINAPI *f)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN) = (void *)do_sistema("DirectInput8Create");
    return f ? f(h, ver, riid, out, unk) : E_FAIL;
}
HRESULT WINAPI DllGetClassObject(REFCLSID c, REFIID riid, LPVOID *out)
{
    HRESULT (WINAPI *f)(REFCLSID, REFIID, LPVOID *) = (void *)do_sistema("DllGetClassObject");
    return f ? f(c, riid, out) : E_FAIL;
}
HRESULT WINAPI DllCanUnloadNow(void) { return S_FALSE; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD razao, LPVOID r)
{
    (void)r;
    if (razao == DLL_PROCESS_ATTACH) { DisableThreadLibraryCalls(h); camera_liga(); }
    return TRUE;
}
