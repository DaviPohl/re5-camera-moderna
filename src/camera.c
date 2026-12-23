/* CAMERA MODERNA pro Resident Evil 5 (versao Steam atual, re5dx9.exe)
 *
 * A camera e' a do jogo (ombro, altura, zoom), girada em volta do personagem:
 *
 *     PARADO   o mouse gira so' a camera
 *     ANDANDO  modo RE4: o corpo vai virando pra onde a camera olha
 *              modo livre: o corpo alinha uma vez e segue reto
 *     ALINHA   comecou a mirar: o corpo vira rapido pra direcao da camera
 *     MIRA     camera do jogo; o mouse vai um pouco mais lento
 *
 * COMO FUNCIONA
 *   - sMouse::update (0x6658c0) le' o DirectInput uma vez por quadro e grava dX
 *     em +0x2c e dY em +0x30. O mod le' o valor real, usa na camera, e entrega
 *     ao jogo so' o que o corpo precisa pra se alinhar.
 *   - uCameraCtrl::update (0x83def0) roda normal; depois dele a posicao, o alvo
 *     e o campo de visao sao trocados, e devolvidos antes do quadro seguinte.
 *   - Tudo e' conferido antes de mexer: se o jogo for outra versao, os valores
 *     nao batem e o mod nao faz nada.
 *
 * LIMITE: o jogo testa parede na posicao original da camera, nao na girada;
 * colado numa parede, girando, da' pra ver atraves dela.
 */
#include <windows.h>
int _fltused = 0x9875;
#ifdef TESTE
#define ESPERA 5
#else
#define ESPERA 200
#endif
#ifdef TESTE
#define GetTickCount() (*(volatile DWORD *)0x01360200)
#endif

#define VT_CAM       0x00f6ce60u
#define UPD_ESPERADO 0x0083def0u
#define PAD_UPD      0x00c6e150u
#define PAD_UPD_2    0x00c6e156u

#define VT_MOUSE     0x010b8d40u
#define MOUSE_UPD    0x006658c0u
#define M_CURSOR     0x28   /* byte: cursor do Windows visivel */
#define M_DX         0x2c
#define M_DY         0x30
#define M_BOTOES     0x38   /* bit 1 = direito */

#define C_FOV     0x024   /* campo de visao atual (graus); o desejado e' +0x1a0 */
#define C_POS     0x030
#define C_UP      0x040
#define C_ALVO    0x050
#define C_POSA    0x170
#define C_ALVA    0x190
#define C_FOVA    0x1a0
/* +0x1bc nao e' "em jogo": e' "ainda interpolando", cai pra 0 com a camera parada */
#define C_JOGADOR 0x1bf   /* byte: 1 so' na camera do jogador */
#define C_FRENTE  0x220
#define C_CORPO   0x230

/* sCamera do jogo (sBioCamera): o Viewport 0 aponta pra camera que esta' NA TELA.
   em coop a camera do outro jogador tambem vem com C_JOGADOR = 1 */
#define G_SCAMERA    0x0123457cu
#define VT_SCAMERA   0x00f59438u
#define S_NA_TELA    0x34
#define CTRL_BASE    0x380  /* uCameraCtrl -> uCameraBase */

/* personagem: a camera aponta pra ele; posicao, rotacao (quaternion, so' em y) */
#define CAM_DONO     (-0x380 + 0x140)
#define U_POS        0x30
#define U_QUAT       0x40
/* mirando: o jogo APAGA o C_JOGADOR e a altura passa a vir do personagem, nao da
   camera: U_MIRA_V de -1 (CIMA) a 1 (BAIXO), medido no jogo. ela nasce zerada a cada mirada */
#define CAM_ATUAL    (-0x380 + 0x1b0)     /* qual camera o controlador esta' usando */
#define CAM_QFPS     (0xe00 - 0x380)
#define Q_MIRANDO    0x1b1
#define U_MIRA_V     0x290c               /* soma do mouse */
#define U_MIRA_V2    0x2908               /* o que a camera le' */
#define U_MIRA_PAD   0x2dc8               /* o mesmo, no controle */
/* sKeyboard: mapa de bits por tecla (VK). agora, apertou, mudou, repetiu */
#define VT_TECLADO   0x010b8cf8u
#define TECLADO_UPD  0x00665030u
#define T_AGORA      0x120

/* sPad do jogo: copia o XInput cru (direita e cima positivos) em cada controle */
#define VT_SPAD      0x00f5fcd4u
#define SPAD_UPD     0x0079a9e0u
#define S_PASSO      0x2c0  /* um bloco por controle (2) */
#define S_BTN        0x190
#define S_RX         0x1a8
#define S_RY         0x1ac
#define S_LX         0x1b0
#define S_LY         0x1b4

#define P_IDX   0x010
#define P_BTN   0x034
#define P_APERTOU 0x03c
#define P_SOLTOU  0x040
#define B_CORRE 0x4000      /* correr, ja' na numeracao do jogo */
#define P_POWL  0x1d4
#define P_POWR  0x1d8
#define P_MX    0x20c
#define P_MY    0x210

#define PI 3.14159265f

/* ------------------------------ basico ------------------------------ */
static int le(DWORD src, void *dst, DWORD n)
{
    SIZE_T lidos = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(DWORD_PTR)src, dst, n, &lidos) && lidos == n;
}

/* ------------------------------ matematica ------------------------------ */
static float abs_f(float v) { return v < 0.0f ? -v : v; }
static float prende(float v, float t) { return v > t ? t : v < -t ? -t : v; }
static int sadio(float v, float teto)
{
    DWORD b = *(DWORD *)&v;
    return ((b >> 23) & 0xff) != 0xff && abs_f(v) <= teto;
}
static int sadio3(const float *v) { return sadio(v[0], 1e7f) && sadio(v[1], 1e7f) && sadio(v[2], 1e7f); }
static float embrulha(float a)
{
    float k = a * (1.0f / (2.0f * PI));
    int n = (int)(k >= 0.0f ? k + 0.5f : k - 0.5f);
    return a - (float)n * (2.0f * PI);
}
static float seno(float x)
{
    float x2;
    x = embrulha(x);
    if (x > PI * 0.5f) x = PI - x; else if (x < -PI * 0.5f) x = -PI - x;
    x2 = x * x;
    return x * (1.0f - x2 * (0.16666667f - x2 * (0.00833333f - x2 * (0.00019841f - x2 * 0.0000027557f))));
}
static float cosseno(float x) { return seno(x + PI * 0.5f); }
static float raiz(float v)
{
    if (!(v > 0.0f)) return 0.0f;
    __asm__("sqrtss %0, %0" : "+x"(v));
    return v;
}
static float atan2_f(float y, float x)
{
    float ax = abs_f(x), ay = abs_f(y), a, t, r;
    if (ax + ay < 1.0e-6f) return 0.0f;
    a = ax > ay ? ay / ax : ax / ay;
    t = a * a;
    /* Hastings, erro < 1e-5 rad */
    r = a * (0.9998660f + t * (-0.3302995f + t * (0.1801410f + t * (-0.0851330f + t * 0.0208351f))));
    if (ay > ax) r = PI * 0.5f - r;
    if (x < 0.0f) r = PI - r;
    return y < 0.0f ? -r : r;
}
/* mao DIREITA, y pra cima: virar pra direita DIMINUI o angulo */
static float rumo(const float *de, const float *para) { return atan2_f(para[0] - de[0], para[2] - de[2]); }
static void gira(float *v, const float *c, float s, float k)
{
    float x = v[0] - c[0], z = v[2] - c[2];
    v[0] = c[0] + x * k + z * s;
    v[2] = c[2] - x * s + z * k;
}

/* ------------------------------ estado ------------------------------ */
enum { FORA, PARADO, ANDANDO, ALINHA, MIRA };

static volatile LONG livre = 1;            /* comeca LIGADA */
static volatile LONG estado = FORA;
static volatile LONG pedido_parar = 0, morreu = 0;
static volatile LONG dentro = 0, dentro_pad = 0, dentro_mouse = 0, quadros = 0;
static volatile float ajuste = 1.0f;       /* numpad +/- */

static volatile float mx_pend = 0.0f;      /* mouse real ainda nao usado pela camera */
static volatile float erro = 0.0f;         /* camera - corpo */
static volatile float pow_l = 0.0f;
static volatile LONG  modo_pad = 0;        /* 1 = controle na mao, 0 = teclado e mouse */
static volatile LONG  pad_i = 0;
static volatile float px_pend = 0.0f, py_pend = 0.0f;   /* giro pedido no analogico (rad) */
static volatile float ry_env = 0.0f;       /* analogico vertical que o jogo recebeu */
static float sinal_v = 1.0f, soma_v = 0.0f;/* -1 = "inverter vertical" ligado no jogo (aprendido) */
static volatile float sens_pad = 1.0f;     /* sensibilidade no controle */
static volatile float centro_quer = 0.90f; /* camera do lado esquerdo (Sheva): quanto puxa pro centro */
static volatile float centro_mira = 0.60f; /* o mesmo, mirando: menos, pra cabeca dela nao tapar o alvo */
static float centro = 0.0f;
/* controle: o jogo so' corre com o botao SEGURADO e o analogico esquerdo num cone
   pra frente. aqui: um toque prende a corrida, e o corpo vira pra onde o analogico
   aponta (em relacao a camera) enquanto o jogo so' ve "pra frente" */
static volatile LONG  corre_toque = 1, corre_preso = 0, corre_real = 0;
static volatile float ls_ang = 0.0f;       /* + = esquerda */
static volatile LONG  ls_vira = 0;         /* 1 = estou convertendo o analogico em giro */
static volatile LONG  solto = 0;           /* o personagem esta' mesmo andando pra frente */
#define PAD_GIRO 2.7f                      /* rad/s com o analogico no fim */
#define PAD_SOBE 1.7f
static volatile DWORD t_cam = 0;           /* ultimo quadro da camera do jogador */
static DWORD t_estado = 0;
static int   firme = 0;                    /* quadros seguidos alinhado */
static float yaw = 0.0f, resto = 0.0f, resto_v = 0.0f, peso = 0.0f;

/* radianos de corpo por ponto de mouse: APRENDIDO jogando. [0] andando, [1] mirando */
static float ganho[3] = { 0.0018f, 0.0015f, 0.0020f };   /* andando, mirando, correndo */
static volatile LONG qual_g = 0;
#define SENS   0.0008f                     /* camera: rad por ponto do mouse */
#define SENS_V 0.0007f                     /* sobe/desce: quase igual a horizontal */
static volatile float fov_quer = 5.0f;     /* graus a mais fora da mira */
static volatile float mira_vel = 0.80f;    /* mirando: fracao do mouse que o jogo recebe */
#define INCL_CIMA   0.70f                  /* limites do olhar (rad) */
#define INCL_BAIXO -0.80f
static volatile float extra_quer = 40.0f;  /* cm pra tras alem da camera do jogo */
static float extra = 0.0f;
static volatile LONG segue = 0;            /* F9 */
static volatile LONG botoes = 0, cursor = 0;
static volatile LONG virando = 0;          /* corpo ainda se alinhando */
static float yaw_corpo = 0.0f;             /* pra onde o corpo tem que ir */
/* inclinacao (elevacao do olhar, rad, + = pra cima) */
static volatile float my_pend = 0.0f;
static float incl = 0.0f, incl_ant = 0.0f; /* a minha / a do jogo no quadro anterior */
static volatile float erro_v = 0.0f;       /* minha - do jogo */
static float ganho_v = 0.00032f;           /* ritmo vertical DO JOGO, rad por ponto (sempre positivo) */
static volatile float env_v = 0.0f;        /* mouse vertical que o jogo recebeu */
static int   amostras_v = 0, jv_n = 0;
static float jv_mouse = 0.0f, jv_abs = 0.0f, jv_incl = 0.0f, sobra_v = 0.0f;
static volatile LONG pad_corre = 0;
static float sobra_mx = 0.0f, sobra_my = 0.0f;  /* arredondamento do mouse na mira */
static volatile LONG  diag = 0;            /* W+A = 1, W+D = -1: o corpo vira 45 graus e o jogo so' ve o W */
static LONG  diag_ant = 0;
static float yaw_base = 0.0f;
static volatile DWORD t_mira = 0;          /* quando clicou pra mirar */
/* giro do corpo: o jogo limita a uns 110 graus/s; eu completo */
static int   pronto = 0;                    /* personagem com a arma levantada */
static float mira_p = 0.0f, mira_meu = 0.0f;  /* altura da mira na escala do jogo */
static int   mira_n = 0;
static float incl_mira = 0.0f;
static DWORD t_livre = 0;                  /* ultima vez que estava mirando */
static float corpo_meu = 0.0f, corpo_pre = 0.0f, desvio = 0.0f;
static int   giro_ok = 0, giro_voto = 0, giro_fora = 0, giro_escrevi = 0;
static BYTE *giro_de = 0;
#define GIRO_K   14.0f                     /* 1/s: quao rapido alcanca */
#define GIRO_MAX 8.5f                      /* rad/s */
static float sobra = 0.0f;                 /* arredondamento do mouse sintetico */
static int   amostras[3];
static volatile float env_soma = 0.0f;     /* mouse que o corpo recebeu na janela */
static volatile float env_abs = 0.0f;
static float corpo_soma = 0.0f, corpo_ant = 0.0f;
static int   jan_n = 0, jan_est = -1;

static int   tem_salvo = 0;
static float s_jogo[9], s_meu[9];          /* pos, up, alvo: do jogo / o que escrevi */
static BYTE *s_de = 0;
static float fov_mais = 0.0f, s_fov = 0.0f, s_fov_meu = 0.0f;

typedef void (__thiscall *pfnUpd)(void *self, float dt);
typedef void (__thiscall *pfnPad)(void *self);
static int g_cam = 0, g_mouse = 0, g_spad = 0, g_tec = 0;
static pfnPad pad_tramp = 0;


static int tecla(int vk)
{
#ifdef TESTE
    return ((volatile BYTE *)0x01360000)[vk];
#else
    /* com outra janela na frente, as teclas nao sao pro jogo */
    HWND w = GetForegroundWindow(); DWORD pid = 0;
    if (w) { GetWindowThreadProcessId(w, &pid); if (pid != GetCurrentProcessId()) return 0; }
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
#endif
}

/* ------------------------------ a camera ------------------------------ */
static void pega(BYTE *o, float *v)
{
    int i;
    for (i = 0; i < 3; i++) {
        v[i]     = *(float *)(o + C_POS  + i * 4);
        v[i + 3] = *(float *)(o + C_UP   + i * 4);
        v[i + 6] = *(float *)(o + C_ALVO + i * 4);
    }
}
static void poe(BYTE *o, const float *v)
{
    int i;
    for (i = 0; i < 3; i++) {
        *(float *)(o + C_POS  + i * 4) = v[i];
        *(float *)(o + C_UP   + i * 4) = v[i + 3];
        *(float *)(o + C_ALVO + i * 4) = v[i + 6];
    }
}
static void devolve(BYTE *o)
{
    float v[9]; int i;
    if (!tem_salvo || s_de != o) return;
    tem_salvo = 0;
    /* sempre antes do update: o jogo interpola a partir deste valor */
    if (*(DWORD *)(o + C_FOV) == *(DWORD *)&s_fov_meu) *(float *)(o + C_FOV) = s_fov;
    pega(o, v);
    /* se o jogo reescreveu (troca de cena), o valor novo dele e' que vale */
    for (i = 0; i < 9; i++) if (*(DWORD *)&v[i] != *(DWORD *)&s_meu[i]) return;
    poe(o, s_jogo);
}

/* janela curta; so' vale se o mouse foi todo pro mesmo lado (assim o atraso de
   1-2 quadros do jogo quase nao pesa). converge em 2-3 janelas, depois assenta */
static void aprende(float corpo)
{
    int qual = qual_g;
    corpo_soma += embrulha(corpo - corpo_ant);
    corpo_ant = corpo;
    if (jan_est != qual || estado == PARADO) { jan_est = estado == PARADO ? -1 : qual; jan_n = 0; corpo_soma = env_soma = env_abs = 0.0f; return; }
    if (++jan_n < 8) return;
    if (env_abs > 3.0f && abs_f(corpo_soma) > 0.02f && abs_f(env_soma) > 0.85f * env_abs && abs_f(corpo_soma) < 2.8f) {
        float k = -corpo_soma / env_soma;
        if (k > 0.0008f && k < 0.0070f) {
            float p = amostras[qual] < 4 ? 0.6f : amostras[qual] < 20 ? 0.2f : 0.03f;
            ganho[qual] += (k - ganho[qual]) * p;
            if (amostras[qual]++ == 0 && qual == 0 && amostras[1] == 0) ganho[1] = ganho[0];
        }
    }
    jan_n = 0; corpo_soma = env_soma = env_abs = 0.0f;
}

static float elevacao(const float *de, const float *para)
{
    float x = para[0] - de[0], z = para[2] - de[2];
    return atan2_f(para[1] - de[1], raiz(x * x + z * z));
}
/* gira na vertical, em volta do peito, no plano do olhar (fx,fz) */
static void inclina(float *v, const float *c, float fx, float fz, float s, float k)
{
    float x = v[0] - c[0], y = v[1] - c[1], z = v[2] - c[2], a = x * fx + z * fz, n;
    n = a * k - y * s;
    v[1] = c[1] + a * s + y * k;
    v[0] += (n - a) * fx;
    v[2] += (n - a) * fz;
}
/* opcao "inverter vertical" do mouse, lida da configuracao do jogo. o sentido NUNCA
   e' aprendido: uma vez as trocas de mira ensinaram errado e o mouse inverteu */
#define G_CONFIG 0x011b2158u
static float sentido(void)
{
    BYTE *c = *(BYTE **)G_CONFIG; DWORD v, perfil;
    if (!c) return 1.0f;
    perfil = *(DWORD *)(c + 0x20);
    if (perfil > 8) return 1.0f;
    v = *(DWORD *)(c + perfil * 0x8c74 + 0x9c);
    return v == 1 || v == 3 ? -1.0f : 1.0f;
}
/* sobe/desce: direto do mouse, sem passar pelo jogo */
static void vertical(float doj, float my, float py, int correndo)
{
    float passo = doj - incl_ant, foi = env_v;
    incl_ant = doj; env_v = 0.0f;
    /* o jogo sobe ou desce quando o analogico vai pra cima? (opcao de inverter) */
    if (pronto || estado == ALINHA || estado == MIRA) t_livre = GetTickCount();
    if (modo_pad && estado == MIRA && GetTickCount() - t_estado > 200 && abs_f(ry_env) > 0.4f && abs_f(passo) < 0.2f) {
        soma_v = prende(soma_v + (ry_env > 0.0f ? passo : -passo), 0.30f);
        if (soma_v > 0.12f) sinal_v = 1.0f; else if (soma_v < -0.12f) sinal_v = -1.0f;
    }
    if (estado == MIRA) { jv_n = 0; jv_mouse = jv_abs = jv_incl = 0.0f; return; }
    incl -= my * SENS_V * ajuste * sentido();
    incl += py;
    incl = incl > INCL_CIMA ? INCL_CIMA : incl < INCL_BAIXO ? INCL_BAIXO : incl;
    /* aprende o ritmo do jogo com o que EU mando pra ele (serve pra levar a mira) */
    /* perto de uma mira a camera do jogo pula sozinha: nao serve de aula */
    if (correndo || pronto || estado == ALINHA || GetTickCount() - t_livre < 800) { jv_n = 0; jv_mouse = jv_abs = jv_incl = 0.0f; return; }
    jv_mouse += foi; jv_abs += abs_f(foi); jv_incl += passo;
    if (++jv_n < 12) return;
    if (jv_abs > 40.0f && abs_f(jv_mouse) > 0.85f * jv_abs) {
        float k = -jv_incl / jv_mouse * sentido();
        if (k > 0.0001f && k < 0.0020f) {
            ganho_v += (k - ganho_v) * (amostras_v < 5 ? 0.5f : 0.1f);
            amostras_v++;
        }
    }
    jv_n = 0; jv_mouse = jv_abs = jv_incl = 0.0f;
}

static int na_tela(BYTE *o, DWORD agora)
{
    static BYTE *presa = 0;
    BYTE *s = *(BYTE **)G_SCAMERA;
    if (s && *(DWORD *)s == VT_SCAMERA) {
        BYTE *c = *(BYTE **)(s + S_NA_TELA);
        return c && c + CTRL_BASE == o;
    }
    /* sem o gerente: pelo menos nunca alterna entre duas */
    if (presa && presa != o && agora - t_cam < 1000) return 0;
    presa = o;
    return 1;
}

static float relogio(int q);
/* so' conta como "andando" se ele se desloca pra onde esta' virado, no chao */
static void ve_andar(const float *pe, float corpo)
{
    static float ant[3]; static int n = 0; static float dx = 0.0f, dz = 0.0f, tt = 0.0f;
    float dt = relogio(2), v;
    dx += pe[0] - ant[0]; dz += pe[2] - ant[2]; tt += dt;
    if (abs_f(pe[0] - ant[0]) + abs_f(pe[2] - ant[2]) > 100.0f || dt <= 0.0f) { dx = dz = tt = 0.0f; n = 0; solto = 0; }
    ant[0] = pe[0]; ant[1] = pe[1]; ant[2] = pe[2];
    if (tt < 0.045f) return;
    v = raiz(dx * dx + dz * dz) / tt;
    n = v > 70.0f && v < 800.0f && abs_f(embrulha(atan2_f(dx, dz) - corpo)) < 0.6f ? n + 1 : 0;
    solto = n >= 2;
    dx = dz = tt = 0.0f;
}
static int mirando_agora(BYTE *o)
{
    return *(BYTE **)(o + CAM_ATUAL) == o + CAM_QFPS && o[CAM_QFPS + Q_MIRANDO] == 1;
}
/* angulo do olhar -> escala da mira. saiu dos quadros-chave de mira do jogo
   (cima +48, meio -6, baixo -49 graus); o que faltar a realimentacao corrige.
   negativo = pra cima: com 0.98 o jogo foi a -48 graus */
static float altura_mira(float a)
{
    float k = cosseno(a), v = (300.0f * seno(a) / (k > 0.2f ? k : 0.2f) + 30.0f);
    return -prende(v > 0.0f ? v / 360.0f : v / 315.0f, 0.97f);
}
static void mira_altura(BYTE *o, float el_a, float my, DWORD agora)
{
    BYTE *u = *(BYTE **)(o + CAM_DONO); float *p, cur;
    if (!u || !pronto) return;
    p = (float *)(u + (modo_pad ? U_MIRA_PAD : U_MIRA_V));
    cur = *p;
    if (!sadio(cur, 4.0f)) return;
    if (estado == ALINHA) {
        if (mira_n == 0) mira_p = altura_mira(incl);
        else {
            mira_p += altura_mira(incl) - altura_mira(incl_mira);        /* o dono mexeu o mouse */
            /* so' corrige quando o que eu escrevi ficou (enquanto a arma sobe o jogo zera) */
            if (abs_f(cur - mira_meu) < 0.10f && mira_n > 2) mira_p += prende((altura_mira(incl) - altura_mira(el_a)) * 0.25f, 0.05f);
        }
        mira_p = prende(mira_p, 0.98f); mira_n++; incl_mira = incl;
    } else if (estado == MIRA && agora - t_mira < 1500 && abs_f(cur - mira_meu) > 0.12f && abs_f(my) < 20.0f)
        ;                                            /* zerou depois de entregue: devolve */
    else { mira_p = mira_meu = cur; return; }
    *p = mira_meu = mira_p;
    if (!modo_pad) *(float *)(u + U_MIRA_V2) = mira_p;
}
/* o jogo vira o corpo devagar (110 graus/s). aqui eu completo o giro que ELE ja'
   comecou: se ele nao esta' aceitando girar (escada, golpe, cena), nao faco nada */
static void gira_corpo(BYTE *o, const float *pe, float vis_a)
{
    BYTE *u = *(BYTE **)(o + CAM_DONO); float *q, a, dele, falta, dt = relogio(1), passo;
    if (!u || giro_fora) return;
    q = (float *)(u + U_QUAT);
    if (!sadio(q[1], 1.01f) || !sadio(q[3], 1.01f) || !sadio(q[0], 0.02f) || !sadio(q[2], 0.02f) ||
        abs_f(q[1] * q[1] + q[3] * q[3] - 1.0f) > 0.01f || abs_f(*(float *)(u + U_POS) - pe[0]) > 150.0f ||
        abs_f(*(float *)(u + U_POS + 8) - pe[2]) > 150.0f) { giro_de = 0; giro_ok = 0; giro_escrevi = 0; return; }
    a = embrulha(2.0f * atan2_f(q[1], q[3]));
    if (pronto || giro_de != u) {      /* mirando quem gira e' o mouse: o corpo vai junto, sem limite */
        giro_de = u; corpo_meu = corpo_pre = a; desvio = embrulha(vis_a - a); giro_ok = 0; giro_escrevi = 0;
        if (pronto) return;
    }
    dele = embrulha(a - corpo_meu);
    if (giro_escrevi) {     /* o que eu escrevi ficou? se o jogo desfaz, desisto de vez */
        giro_voto += abs_f(dele) <= abs_f(embrulha(a - corpo_pre)) ? 1 : -2;
        if (giro_voto > 40) giro_voto = 40;
        if (giro_voto < -20) { giro_fora = 1; return; }
        giro_escrevi = 0;
    }
    desvio += embrulha(vis_a - a - desvio) * prende(dt * 2.0f, 1.0f);     /* camera do jogo x corpo: devagar */
    falta = embrulha(yaw_corpo - desvio - a);
    if (abs_f(dele) > 0.004f && dele * falta > 0.0f) giro_ok = 4; else if (giro_ok > 0) giro_ok--;
    corpo_meu = corpo_pre = a;
    if (!virando || estado == MIRA || estado == PARADO || !(giro_ok || (modo_pad && solto)) || abs_f(falta) < 0.03f || dt <= 0.0f) return;
    passo = falta * prende(dt * GIRO_K, 0.5f);
    passo = prende(passo, GIRO_MAX * dt);
    a = embrulha(a + passo); corpo_meu = a; giro_escrevi = abs_f(passo) > 0.01f;
    { float m = q[3] * cosseno(a * 0.5f) + q[1] * seno(a * 0.5f) < 0.0f ? -1.0f : 1.0f;
      q[1] = m * seno(a * 0.5f); q[3] = m * cosseno(a * 0.5f); }
}

static void camera(BYTE *o)
{
    float v[9], pe[3], corpo, vis, vis_a, d, s, k, fov;
    const float *fr = (const float *)(o + C_FRENTE);
    float zero[3] = { 0.0f, 0.0f, 0.0f };
    DWORD agora = GetTickCount();
    LONG novo;
    float mx, my, px, py, dist2, ex, el, el_a, dv, meio[3];
    int correndo;
    int i, mirando, andando;

    i = mirando_agora(o);
    if ((!o[C_JOGADOR] && !i) || !na_tela(o, agora)) return;
    pronto = i;
    pega(o, v);
    for (i = 0; i < 3; i++) pe[i] = *(float *)(o + C_CORPO + i * 4);
    fov = *(float *)(o + C_FOVA);
    if (!sadio3(v) || !sadio3(v + 6) || !sadio3(pe) || !sadio(fr[0], 1.1f) || !sadio(fr[2], 1.1f)) { estado = FORA; return; }
    if (abs_f(fr[0]) + abs_f(fr[2]) < 0.5f) { estado = FORA; return; }
    /* enquadramento dirigido (cutscene, veiculo): a camera nao esta' no ombro */
    if (abs_f(v[0] - pe[0]) + abs_f(v[1] - pe[1]) + abs_f(v[2] - pe[2]) > 700.0f) { estado = FORA; return; }

    corpo = atan2_f(fr[0], fr[2]);
    vis   = rumo(v, v + 6);
    vis_a = rumo((float *)(o + C_POSA), (float *)(o + C_ALVA));

    if (!livre || agora - t_cam > 1000) estado = FORA;
    t_cam = agora;
    mx = mx_pend; mx_pend = 0.0f;
    my = my_pend; my_pend = 0.0f;
    px = px_pend; px_pend = 0.0f;
    py = py_pend; py_pend = 0.0f;
    el   = elevacao(v, v + 6);
    el_a = elevacao((float *)(o + C_POSA), (float *)(o + C_ALVA));
    if (estado == FORA) {
        /* entra colado na camera do jogo: sem pulo */
        yaw = vis; corpo_ant = corpo; erro = 0.0f; fov_mais = 0.0f; centro = 0.0f;
        incl = el; incl_ant = el_a; erro_v = 0.0f;
        if (!livre) return;
        estado = PARADO; t_estado = agora;
    }
    aprende(corpo);

    { const float *q = (const float *)(o + C_POSA);
      float ax = q[0] - pe[0], az = q[2] - pe[2];
      dist2 = ax * ax + az * az; }
    mirando = pronto;
    andando = pow_l > 0.15f || tecla('W') || tecla('A') || tecla('S') || tecla('D');
    novo = mirando ? (estado == MIRA ? MIRA : ALINHA) : andando ? ANDANDO : PARADO;

    if (estado != MIRA) yaw = embrulha(yaw - mx * SENS * ajuste - px);
    if (novo != estado) {
        estado = novo; t_estado = agora; firme = 0; sobra = 0.0f;
        virando = novo == ANDANDO || novo == ALINHA;
        if (novo == ALINHA) { t_mira = agora; mira_n = 0; }
        yaw_base = yaw; diag_ant = 0;
        yaw_corpo = yaw;               /* direcao decidida AGORA */
    }
    if (estado == ALINHA || (estado == ANDANDO && (segue || modo_pad))) { yaw_corpo = yaw; virando = 1; }
    if (estado == ANDANDO) {
        LONG g = diag;
        if (modo_pad) {
            if (ls_vira) yaw_corpo = embrulha(yaw + ls_ang);
        } else if (!segue) {
            if (g != diag_ant) { virando = 1; firme = 0; t_estado = agora; yaw_base = yaw; }
            yaw_corpo = yaw_base;
        }
        diag_ant = g;
        yaw_corpo = embrulha(yaw_corpo + (float)g * (PI * 0.25f));
    }

    correndo = estado == ANDANDO && (pad_corre || tecla(VK_SHIFT));
    qual_g = (estado == MIRA || estado == ALINHA) ? 1 : correndo ? 2 : 0;
    vertical(el_a, my, py, correndo);
    erro_v = incl - el_a;

    erro = embrulha(yaw_corpo - vis_a);
    firme = abs_f(erro) < (modo_pad ? 0.07f : 0.04f) &&
            (estado != ALINHA || abs_f(erro_v) < 0.06f || agora - t_estado > (DWORD)(modo_pad ? 1200 : 900)) ? firme + 1 : 0;
    if (estado == ANDANDO && !segue && !modo_pad && virando && (firme >= 3 || agora - t_estado > 1500)) virando = 0;
    if (estado == ALINHA && (firme >= 3 || agora - t_estado > (DWORD)(modo_pad ? 1600 : 1000))) { estado = MIRA; t_estado = agora; resto = erro; resto_v = erro_v; peso = 1.0f; }

    ve_andar(pe, corpo);
    gira_corpo(o, pe, vis_a);
    mira_altura(o, el_a, my, agora);

    d = embrulha(yaw - vis);
    dv = incl - el;
    if (estado == MIRA) {
        /* entrega suave: some com o que faltou alinhar e com a minha suavizacao */
        resto *= 0.80f; resto_v *= 0.80f; peso *= 0.80f;
        if (peso < 0.002f) { peso = 0.0f; resto = 0.0f; resto_v = 0.0f; }
        d = resto + peso * embrulha(vis_a - vis);
        yaw = embrulha(vis + d);
        dv = resto_v + peso * (el_a - el);
        incl = el + dv;
    }

    /* afasta na linha do olhar. some na mira (o laser tem que bater) e quando
       o proprio jogo puxou a camera por causa de parede */
    ex = estado == MIRA || estado == ALINHA ? 0.0f : extra_quer;
    if (ex > 0.0f && dist2 < 150.0f * 150.0f) ex = dist2 < 115.0f * 115.0f ? 0.0f : ex * (dist2 - 13225.0f) / 9275.0f;
    if (abs_f(incl) > 0.15f) ex *= 1.15f - abs_f(incl);      /* olhando muito pra cima/baixo chega perto: teto e chao */
    extra += (ex - extra) * 0.12f;
    /* campo de visao: abre fora da mira, some mirando (zoom e laser iguais aos do jogo) */
    fov_mais += ((estado == MIRA || estado == ALINHA ? 0.0f : fov_quer) - fov_mais) * 0.12f;
    if (abs_f(fov_mais) < 0.01f) fov_mais = 0.0f;
    {   float q = centro_quer;
        if (estado == MIRA || estado == ALINHA)     /* luneta (camera colada no olho ou zoom forte): nao mexe */
            q = dist2 > 60.0f * 60.0f && fov > 25.0f ? centro_mira : 0.0f;
        centro += (q - centro) * 0.12f; }
    if (abs_f(centro) < 0.002f) centro = 0.0f;
    if (d == 0.0f && dv == 0.0f && abs_f(extra) < 0.05f && fov_mais == 0.0f && centro == 0.0f) return;
    s_fov = s_fov_meu = *(float *)(o + C_FOV);
    if (sadio(s_fov, 120.0f) && s_fov > 5.0f) { s_fov_meu = s_fov + fov_mais; *(float *)(o + C_FOV) = s_fov_meu; }
    for (i = 0; i < 9; i++) s_jogo[i] = v[i];
    s = seno(d); k = cosseno(d);
    gira(v, pe, s, k); gira(v + 3, zero, s, k); gira(v + 6, pe, s, k);
    {   /* eixo do CORPO (o olhar e' um pouco virado pra dentro por causa do ombro).
           correndo, a camera do jogo vem uns 15 cm atrasada: o centro vai junto,
           senao esse atraso vira altura quando eu inclino */
        float eixo = yaw + embrulha(corpo - vis_a), fx = seno(eixo), fz = cosseno(eixo);
        const float *pa = (const float *)(o + C_POSA), *aa = (const float *)(o + C_ALVA);
        meio[0] = pe[0] + prende((s_jogo[0] - pa[0] + s_jogo[6] - aa[0]) * 0.5f, 60.0f);
        meio[1] = pe[1] + 150.0f;
        meio[2] = pe[2] + prende((s_jogo[2] - pa[2] + s_jogo[8] - aa[2]) * 0.5f, 60.0f);
        gira(meio, pe, s, k);
        s = seno(dv); k = cosseno(dv);
        inclina(v, meio, fx, fz, s, k); inclina(v + 6, meio, fx, fz, s, k); inclina(v + 3, zero, fx, fz, s, k); }
    /* inclinar mexe um pouco no rumo (o olhar e' torto por causa do ombro): crava de volta */
    if (estado != MIRA) {
        float r = embrulha(yaw - rumo(v, v + 6));
        if (abs_f(r) > 0.0005f && abs_f(r) < 0.8f) { s = seno(r); k = cosseno(r); gira(v, pe, s, k); gira(v + 3, zero, s, k); gira(v + 6, pe, s, k); }
    }
    {   float x = v[6] - v[0], y = v[7] - v[1], z = v[8] - v[2], n = raiz(x * x + y * y + z * z);
        if (n > 1.0f) { n = extra / n; v[0] -= x * n; v[1] -= y * n; v[2] -= z * n; } }
    {   /* camera do lado ESQUERDO (a Sheva): ela ficava jogada na direita da tela.
           anda de lado, olho e alvo juntos: nao muda o angulo do olhar */
        float fx = v[6] - v[0], fz = v[8] - v[2], n = raiz(fx * fx + fz * fz), lado;
        if (n > 1.0f && centro > 0.0f) {
            fx /= n; fz /= n;
            lado = (v[2] - pe[2]) * fx - (v[0] - pe[0]) * fz;    /* + = direita */
            if (lado < 0.0f) {
                n = prende(-lado * centro, 45.0f);
                v[0] -= fz * n; v[6] -= fz * n; v[2] += fx * n; v[8] += fx * n;
            }
        } }
    if (v[1] < pe[1] + 35.0f && v[7] > v[1] + 1.0f) {    /* chao: chega perto na linha do olhar, sem mudar o angulo */
        float n = (pe[1] + 35.0f - v[1]) / (v[7] - v[1]);
        if (n > 0.7f) n = 0.7f;
        for (i = 0; i < 3; i++) v[i] += (v[i + 6] - v[i]) * n;
    }
    poe(o, v);
    for (i = 0; i < 9; i++) s_meu[i] = v[i];
    s_de = o; tem_salvo = 1;
}

static void __thiscall upd_hook(void *self, float dt)
{
    __atomic_add_fetch(&dentro, 1, __ATOMIC_SEQ_CST);
    devolve((BYTE *)self);
    ((pfnUpd)(DWORD_PTR)UPD_ESPERADO)(self, dt);
    quadros++;
    if (!pedido_parar) camera((BYTE *)self);
    __atomic_add_fetch(&dentro, -1, __ATOMIC_SEQ_CST);
}

/* ------------------------------ o mouse ------------------------------ */
static void __thiscall mouse_hook(void *self)
{
    BYTE *m = (BYTE *)self;
    int cru, cy; float env;
    __atomic_add_fetch(&dentro_mouse, 1, __ATOMIC_SEQ_CST);
    ((pfnPad)(DWORD_PTR)MOUSE_UPD)(self);
    cru = *(int *)(m + M_DX);
    botoes = *(LONG *)(m + M_BOTOES);
    cursor = m[M_CURSOR];
    env = (float)cru;
    if (cru > 3 || cru < -3 || botoes) modo_pad = 0;
    if (!pedido_parar && livre && estado != FORA && GetTickCount() - t_cam < 200 && cru < 4000 && cru > -4000) {
        mx_pend += (float)cru;
        cy = *(int *)(m + M_DY);
        if (cy > -4000 && cy < 4000) { my_pend += (float)cy; }
        /* fora da mira o jogo fica olhando reto (zoom e distancia constantes) */
        if (estado != MIRA) {
            float q = incl - erro_v, e = 0.0f;       /* = o olhar do jogo */
            q = estado != ALINHA && abs_f(q) > 0.07f ? -q : 0.0f;
            if (modo_pad) q = 0.0f;              /* quem guia o jogo e' o analogico virtual */
            if (q != 0.0f) e = prende(-q * 0.35f / ganho_v, 40.0f) * sentido() + sobra_v;
            *(int *)(m + M_DY) = (int)e; sobra_v = e - (float)(int)e;
            env_v += (float)(int)e;
        }
        if (estado != MIRA) {
            float env_cru = env;
            env = 0.0f;
            if (virando && !modo_pad) {
                float k = ganho[qual_g];
                env = prende(-erro * (estado == ALINHA ? 0.25f : 0.16f) / k + (estado == ALINHA ? env_cru * SENS * ajuste / k : 0.0f), 0.30f / k) + sobra;
                cru = (int)env; sobra = env - (float)cru; env = (float)cru;
            }
            *(int *)(m + M_DX) = (int)env;
            sobra_mx = sobra_my = 0.0f;
        } else {
            float e = (float)cru * mira_vel + sobra_mx;
            *(int *)(m + M_DX) = (int)e; sobra_mx = e - (float)(int)e; env = (float)(int)e;
            if (cy > -4000 && cy < 4000) {
                e = (float)cy * mira_vel + sobra_my;
                *(int *)(m + M_DY) = (int)e; sobra_my = e - (float)(int)e;
            }
        }
        env_soma += env; env_abs += abs_f(env);
    }
    __atomic_add_fetch(&dentro_mouse, -1, __ATOMIC_SEQ_CST);
}
/* ------------------------------ o teclado ------------------------------ */
/* W+A / W+D: o jogo larga a corrida e anda de lado. escondo o A/D dele e viro o corpo 45 graus */
static void __thiscall teclado_hook(void *self)
{
    DWORD *b; LONG g = 0; int i;
    __atomic_add_fetch(&dentro_mouse, 1, __ATOMIC_SEQ_CST);
    ((pfnPad)(DWORD_PTR)TECLADO_UPD)(self);
    b = (DWORD *)((BYTE *)self + T_AGORA) + 2;       /* VK 0x40..0x5f */
#define BIT(t) (1u << ((t) & 31))
    if (!pedido_parar && livre && estado == ANDANDO && !modo_pad && GetTickCount() - t_cam < 200 &&
        (*b & BIT('W')) && !(*b & BIT('S'))) {
        g = ((*b & BIT('A')) ? 1 : 0) - ((*b & BIT('D')) ? 1 : 0);
        if (g) for (i = 0; i < 6; i++) if (i != 1) b[i * 8] &= ~(BIT('A') | BIT('D'));
    }
    diag = g;
    __atomic_add_fetch(&dentro_mouse, -1, __ATOMIC_SEQ_CST);
}

/* ------------------------------ o controle ------------------------------ */
static float relogio(int q)      /* segundos desde a ultima chamada (q: quem pergunta) */
{
#ifdef TESTE
    static DWORD ant[3]; DWORD n = GetTickCount(); float r = (float)(int)(n - ant[q]) * 0.001f; ant[q] = n;
#else
    static LARGE_INTEGER ant[3]; static float freq = 0.0f; LARGE_INTEGER n; float r;
    if (freq == 0.0f) { QueryPerformanceFrequency(&n); freq = (float)(int)n.u.LowPart; }
    QueryPerformanceCounter(&n);
    r = (float)(int)(n.u.LowPart - ant[q].u.LowPart) / freq; ant[q] = n;
#endif
    return r > 0.0f && r < 0.1f ? r : 0.0f;
}
/* analogico virtual: o jogo ignora abaixo de 0.3, entao ou e' zero ou passa disso */
static int empurra(float v, float morto)
{
    if (abs_f(v) < morto) return 0;
    v = prende(v, 1.0f);
    if (abs_f(v) < 0.42f) v = v < 0.0f ? -0.42f : 0.42f;
    return (int)(v * 32767.0f);
}
static void correr(BYTE *d)
{
    static LONG a_ant = 0, valeu = 0; static DWORD t_a = 0, t_ls = 0;
    DWORD agora = GetTickCount();
    float x = prende((float)*(int *)(d + S_LX) / 32767.0f, 1.0f), y = prende((float)*(int *)(d + S_LY) / 32767.0f, 1.0f);
    float n = raiz(x * x + y * y), a = atan2_f(-x, y);
    LONG b = corre_real;
    if (n > 0.35f) t_ls = agora;
    if (b && !a_ant) {                       /* apertou */
        t_a = agora; valeu = corre_toque && !corre_preso && n > 0.35f;
        corre_preso = 0;                     /* correndo preso: outro toque solta */
    } else if (!b && a_ant) {                /* toque curto prende; segurar e soltar para, como no jogo */
        if (valeu && agora - t_a < 350) corre_preso = 1;
        valeu = 0;
    }
    a_ant = b;
    if (agora - t_ls > 130 || pronto || estado == ALINHA || estado == MIRA) corre_preso = 0;
    /* de costas sem estar correndo continua do jogo: passo pra tras e meia-volta */
    ls_vira = 0;
    if ((estado == ANDANDO || estado == PARADO) && !pronto && n > 0.32f && (abs_f(a) < 1.95f || (pad_corre && solto))) {
        ls_vira = 1; ls_ang = a;
        *(int *)(d + S_LX) = 0;
        *(int *)(d + S_LY) = (int)((n > 1.0f ? 1.0f : n) * 32767.0f);
    }
}
static void __thiscall spad_hook(void *self)
{
    BYTE *d; int i; float dt, x, y, n, f;
    __atomic_add_fetch(&dentro_mouse, 1, __ATOMIC_SEQ_CST);
    ((pfnPad)(DWORD_PTR)SPAD_UPD)(self);
    dt = relogio(0);
    for (i = 0; i < 2; i++) {
        d = (BYTE *)self + i * S_PASSO;
        if (*(int *)(d + S_RX) > 9000 || *(int *)(d + S_RX) < -9000 || *(int *)(d + S_RY) > 9000 || *(int *)(d + S_RY) < -9000 ||
            *(int *)(d + S_LX) > 9000 || *(int *)(d + S_LX) < -9000 || *(int *)(d + S_LY) > 9000 || *(int *)(d + S_LY) < -9000 ||
            (*(DWORD *)(d + S_BTN) & 0xffff)) { modo_pad = 1; pad_i = i; break; }
    }
    d = (BYTE *)self + pad_i * S_PASSO;
    if (modo_pad && !pedido_parar && livre && estado != FORA && GetTickCount() - t_cam < 200) {
        x = prende((float)*(int *)(d + S_RX) / 32767.0f, 1.0f);
        y = prende((float)*(int *)(d + S_RY) / 32767.0f, 1.0f);
        if (estado != MIRA) {
            n = raiz(x * x + y * y);
            if (n > 0.18f) {        /* zona morta redonda; perto do centro e' mais fino */
                f = (n - 0.18f) / 0.77f; if (f > 1.0f) f = 1.0f;
                f = f * (0.35f + 0.65f * f) / n * sens_pad * dt;
                px_pend += x * f * PAD_GIRO;
                py_pend += y * f * PAD_SOBE * sinal_v;
            }
            /* andando solto quem vira o corpo e' gira_corpo: o direito fica quieto pra nao atrapalhar a corrida */
            *(int *)(d + S_RX) = virando && !(estado == ANDANDO && solto && !giro_fora) ? empurra(-erro * (estado == ALINHA ? 4.0f : 2.5f), 0.10f) : 0;
            f = estado == ALINHA ? 0.0f : erro_v - incl;        /* ate' o horizonte; mirando, mira_altura cuida */
            i = pad_corre ? 0 : empurra(f * 4.0f * sinal_v, 0.50f);
            *(int *)(d + S_RY) = i;
            y = (float)i / 32767.0f;
        }
        ry_env = y;
        correr(d);
    } else { ry_env = 0.0f; ls_vira = 0; corre_preso = 0; }
    __atomic_add_fetch(&dentro_mouse, -1, __ATOMIC_SEQ_CST);
}
/* cPad: so' leio (andar e correr) */
static void __thiscall pad_hook(void *self)
{
    __atomic_add_fetch(&dentro_pad, 1, __ATOMIC_SEQ_CST);
    if (pad_tramp) pad_tramp(self);
    if (!pedido_parar && self && *(DWORD *)((BYTE *)self + P_IDX) == (DWORD)(modo_pad ? pad_i : 0)) {
        float l = *(float *)((BYTE *)self + P_POWL);
        pow_l = sadio(l, 10.0f) ? l : 0.0f;
        corre_real = (*(DWORD *)((BYTE *)self + P_BTN) & B_CORRE) != 0;
        if (corre_preso && modo_pad && !corre_real) {
            *(DWORD *)((BYTE *)self + P_BTN)     |= B_CORRE;
            *(DWORD *)((BYTE *)self + P_APERTOU) &= ~(DWORD)B_CORRE;
            *(DWORD *)((BYTE *)self + P_SOLTOU)  &= ~(DWORD)B_CORRE;
        }
        pad_corre = (*(DWORD *)((BYTE *)self + P_BTN) & B_CORRE) != 0;   /* so' ao correr */
    }
    __atomic_add_fetch(&dentro_pad, -1, __ATOMIC_SEQ_CST);
}

/* ------------------------------ ganchos ------------------------------ */
static BYTE tramp[16];
static unsigned long long bytes_orig = 0;
static int patch_posto = 0;

static int troca_slot(DWORD onde, DWORD de, DWORD para)
{
    DWORD velho = 0, atual = 0;
    if (!le(onde, &atual, 4) || atual != de) return 0;
    if (!VirtualProtect((void *)(DWORD_PTR)onde, 4, PAGE_EXECUTE_READWRITE, &velho)) return 0;
    *(DWORD *)(DWORD_PTR)onde = para;
    VirtualProtect((void *)(DWORD_PTR)onde, 4, velho, &velho);
    return 1;
}
#define ONDE_CAM   (VT_CAM + 0x40)
#define ONDE_MOUSE (VT_MOUSE + 0x18)
#define ONDE_SPAD  (VT_SPAD + 0x18)
#define ONDE_TEC   (VT_TECLADO + 0x18)
static void instala_hook(void)
{
    if (!g_cam)   g_cam   = troca_slot(ONDE_CAM,   UPD_ESPERADO, (DWORD)(DWORD_PTR)&upd_hook);
    if (!g_tec)   g_tec   = troca_slot(ONDE_TEC,   TECLADO_UPD,  (DWORD)(DWORD_PTR)&teclado_hook);
    if (!g_spad)  g_spad  = troca_slot(ONDE_SPAD,  SPAD_UPD,     (DWORD)(DWORD_PTR)&spad_hook);
    if (!g_mouse) g_mouse = troca_slot(ONDE_MOUSE, MOUSE_UPD,    (DWORD)(DWORD_PTR)&mouse_hook);
}
static void tira_hook(void)
{
    int i;
    if (g_cam)   troca_slot(ONDE_CAM,   (DWORD)(DWORD_PTR)&upd_hook,   UPD_ESPERADO);
    if (g_mouse) troca_slot(ONDE_MOUSE, (DWORD)(DWORD_PTR)&mouse_hook, MOUSE_UPD);
    if (g_spad)  troca_slot(ONDE_SPAD,  (DWORD)(DWORD_PTR)&spad_hook,  SPAD_UPD);
    if (g_tec)   troca_slot(ONDE_TEC,   (DWORD)(DWORD_PTR)&teclado_hook, TECLADO_UPD);
    g_cam = g_mouse = g_spad = g_tec = 0;
    for (i = 0; i < 200 && (dentro || dentro_mouse); i++) Sleep(10);
    Sleep(ESPERA);
}
/* desvio de 5 bytes na entrada do cPad::update; troca atomica de 8 bytes */
static int poe_patch(void)
{
    static const BYTE esperado[6] = { 0x83, 0xec, 0x28, 0x0f, 0x57, 0xc0 };
    unsigned long long atual, novo;
    DWORD velho = 0, rel; int i;
    if (patch_posto) return 1;
    if (!le(PAD_UPD, &atual, 8)) return 0;
    for (i = 0; i < 6; i++) if (((BYTE *)&atual)[i] != esperado[i]) return 0;
    for (i = 0; i < 6; i++) tramp[i] = esperado[i];
    tramp[6] = 0xe9;
    rel = PAD_UPD_2 - ((DWORD)(DWORD_PTR)tramp + 11);
    for (i = 0; i < 4; i++) tramp[7 + i] = (BYTE)(rel >> (8 * i));
    if (!VirtualProtect(tramp, sizeof(tramp), PAGE_EXECUTE_READWRITE, &velho)) return 0;
    pad_tramp = (pfnPad)(DWORD_PTR)tramp;
    rel = (DWORD)(DWORD_PTR)&pad_hook - (PAD_UPD + 5);
    novo = atual;
    ((BYTE *)&novo)[0] = 0xe9;
    for (i = 0; i < 4; i++) ((BYTE *)&novo)[1 + i] = (BYTE)(rel >> (8 * i));
    if (!VirtualProtect((void *)PAD_UPD, 8, PAGE_EXECUTE_READWRITE, &velho)) return 0;
    bytes_orig = atual;
    patch_posto = __sync_val_compare_and_swap((unsigned long long *)PAD_UPD, atual, novo) == atual;
    VirtualProtect((void *)PAD_UPD, 8, velho, &velho);
    return patch_posto;
}
static void tira_patch(void)
{
    DWORD velho = 0; unsigned long long atual; int i;
    if (!patch_posto) return;
    if (le(PAD_UPD, &atual, 8) && VirtualProtect((void *)PAD_UPD, 8, PAGE_EXECUTE_READWRITE, &velho)) {
        __sync_val_compare_and_swap((unsigned long long *)PAD_UPD, atual, bytes_orig);
        VirtualProtect((void *)PAD_UPD, 8, velho, &velho);
    }
    patch_posto = 0;
    for (i = 0; i < 300 && dentro_pad; i++) Sleep(10);
    Sleep(ESPERA);
}

/* ------------------------------ thread ------------------------------ */
#ifdef TESTE
static void ajustes(int gravar) { (void)gravar; }
#else
/* camera-moderna.ini, ao lado do jogo. as teclas gravam nele na hora */
static char ini[MAX_PATH + 32];
static void c_int(char *d, int v)
{
    char t[12]; int n = 0; unsigned u = v < 0 ? (unsigned)-v : (unsigned)v;
    if (v < 0) *d++ = '-';
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    while (n) *d++ = t[--n];
    *d = 0;
}
static int arred(float v) { return (int)(v < 0.0f ? v - 0.5f : v + 0.5f); }
static int pega_ini(const char *nome, int padrao, int menor, int maior)
{
    int v = (int)GetPrivateProfileIntA("camera", nome, padrao, ini);
    return v < menor ? menor : v > maior ? maior : v;
}
static void poe_ini(const char *nome, int v)
{
    char t[16]; c_int(t, v);
    WritePrivateProfileStringA("camera", nome, t, ini);
}
static void ajustes(int gravar)
{
    if (!gravar) {
        const char *nome = "camera-moderna.ini"; int i, n = 0;
        GetModuleFileNameA(NULL, ini, MAX_PATH);
        for (i = 0; ini[i]; i++) if (ini[i] == '\\') n = i + 1;
        for (i = 0; nome[i]; i++) ini[n + i] = nome[i];
        ini[n + i] = 0;
        extra_quer = (float)pega_ini("distancia_cm", 70, -50, 210);
        ajuste     = (float)pega_ini("sensibilidade", 100, 25, 400) / 100.0f;
        mira_vel   = (float)pega_ini("sensibilidade_mira", 80, 20, 200) / 100.0f;
        fov_quer   = (float)pega_ini("campo_de_visao_extra", 5, 0, 30);
        sens_pad   = (float)pega_ini("sensibilidade_controle", 100, 20, 400) / 100.0f;
        centro_quer = (float)pega_ini("centralizar_sheva", 90, 0, 100) / 100.0f;
        corre_toque = pega_ini("correr_com_um_toque", 1, 0, 1);
        centro_mira = (float)pega_ini("centralizar_sheva_mira", 60, 0, 100) / 100.0f;
        segue      = pega_ini("modo_re4", 1, 0, 1);
    }
    poe_ini("distancia_cm", arred(extra_quer));
    poe_ini("sensibilidade", arred(ajuste * 100.0f));
    poe_ini("sensibilidade_mira", arred(mira_vel * 100.0f));
    poe_ini("campo_de_visao_extra", arred(fov_quer));
    poe_ini("sensibilidade_controle", arred(sens_pad * 100.0f));
    poe_ini("centralizar_sheva", arred(centro_quer * 100.0f));
    poe_ini("correr_com_um_toque", corre_toque ? 1 : 0);
    poe_ini("centralizar_sheva_mira", arred(centro_mira * 100.0f));
    poe_ini("modo_re4", segue ? 1 : 0);
}
#endif
static int nova(int vk, int *antes)
{
    int agora = tecla(vk), r = agora && !*antes;
    *antes = agora; return r;
}
static DWORD WINAPI trabalho(LPVOID arg)
{
    int f7 = 0, f9 = 0, f5 = 0, f6 = 0, mais = 0, menos = 0;
    (void)arg;
#ifndef TESTE
    Sleep(20000);    /* o SteamStub ainda esta' descriptografando o jogo */
    if ((DWORD)(DWORD_PTR)GetModuleHandleA(NULL) != 0x400000u) { morreu = 1; return 0; }
#endif
    ajustes(0);
    while (!pedido_parar) {
        float e0 = extra_quer, a0 = ajuste; LONG s0 = segue;
        instala_hook(); poe_patch();
        if (nova(VK_F7, &f7)) livre = !livre;
        if (nova(VK_F9, &f9)) segue = !segue;
        if (nova(VK_F5, &f5) && extra_quer < 200.0f) extra_quer += 15.0f;
        if (nova(VK_F6, &f6) && extra_quer > -40.0f) extra_quer -= 15.0f;
        if (nova(VK_ADD, &mais) && ajuste < 4.0f) ajuste *= 1.15f;
        if (nova(VK_SUBTRACT, &menos) && ajuste > 0.25f) ajuste *= 0.87f;
        if (e0 != extra_quer || a0 != ajuste || s0 != segue) ajustes(1);
        Sleep(25);
    }
    morreu = 1;
    return 0;
}

/* ------------------------------ liga / desliga ------------------------------ */
void WINAPI camera_liga(void)
{
    DWORD tid; HANDLE h;
    pedido_parar = 0; morreu = 0;
    h = CreateThread(NULL, 0, trabalho, NULL, 0, &tid);
    if (h) CloseHandle(h);
}
void WINAPI camera_desliga(void)
{
    int i;
    pedido_parar = 1;
    for (i = 0; i < 200 && !morreu; i++) Sleep(25);
    tira_hook();
    tira_patch();
    Sleep(ESPERA);
}
#ifdef TESTE
BOOL WINAPI DllMain(HINSTANCE h, DWORD razao, LPVOID r) { (void)h; (void)r; (void)razao; return TRUE; }
#endif
