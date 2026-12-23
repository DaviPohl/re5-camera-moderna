/* Launcher.exe do RE5 sem janela preta.
 *
 * O original e' programa de console: abre uma janela preta, chama re5dx9.exe,
 * le' um erro que ele mesmo marcou antes (SetLastError(0x57)), escreve
 * "res = 1, err = 0x00000057" e fica girando em _kbhit() ate' uma tecla.
 * Este faz so' o que interessa: abre o jogo, dorme ate' ele fechar e devolve o
 * codigo de saida (assim a Steam continua sabendo quando o jogo fechou).    */
#include <windows.h>
static char pasta[MAX_PATH], linha[2048];
void inicio(void)
{
    STARTUPINFOA si; PROCESS_INFORMATION pi; DWORD cod = 1; int i, n = 0;
    char *a = GetCommandLineA(), *d; BYTE *z;
    for (z = (BYTE *)&si, i = 0; i < (int)sizeof(si); i++) ((volatile BYTE *)z)[i] = 0;
    si.cb = sizeof(si);
    /* trabalha sempre na pasta do jogo */
    GetModuleFileNameA(NULL, pasta, MAX_PATH);
    for (i = 0; pasta[i]; i++) if (pasta[i] == '\\') n = i;
    if (n) { pasta[n] = 0; SetCurrentDirectoryA(pasta); }
    /* pula o meu proprio nome e repassa o resto (opcoes de inicializacao) */
    if (*a == '"') { a++; while (*a && *a != '"') a++; if (*a) a++; }
    else while (*a && *a != ' ') a++;
    d = linha;
    { const char *e = "re5dx9.exe"; while (*e) *d++ = *e++; }
    while (*a && d < linha + sizeof(linha) - 1) *d++ = *a++;
    *d = 0;
    if (CreateProcessA("re5dx9.exe", linha, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &cod);
    } else
        MessageBoxA(NULL, "Nao consegui abrir o re5dx9.exe.", "Resident Evil 5", MB_ICONERROR);
    ExitProcess(cod);
}
