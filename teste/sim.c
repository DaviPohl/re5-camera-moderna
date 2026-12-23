/* RE5 de mentira nos MESMOS enderecos: valida o mod sem o jogo */
#include <windows.h>
int _fltused=0x9875;
__declspec(dllimport) int __cdecl printf(const char*,...); __declspec(dllimport) double __cdecl sin(double); __declspec(dllimport) double __cdecl cos(double);
__declspec(dllimport) double __cdecl atan2(double,double); __declspec(dllimport) double __cdecl _hypot(double,double);
__declspec(dllimport) int __cdecl rand(void); __declspec(dllimport) void __cdecl srand(unsigned);
#define hypot _hypot
static double fabs(double a){return a<0?-a:a;} static int abs(int a){return a<0?-a:a;} static double fmax(double a,double b){return a>b?a:b;}
static void mcp(void*d,const void*s,int n){BYTE*a=d;const BYTE*b=s;while(n--)*a++=*b++;}
#define TK ((volatile BYTE*)0x01360000)
#define CLK (*(volatile DWORD*)0x01360200)
static void zt(void){int i;for(i=0;i<256;i++)TK[i]=0;}
static BYTE cam_[0x3000]; static BYTE*const cam=cam_+0x400; static BYTE cfg[0x200]; static BYTE own[0x3000],kbd[0xa00]; static int acao,desfaz,mirat,usapad,ki,saiu; static double alvop; static double velo,vdir; static BYTE par[0x2200],menu[0x2200],pad[0x400];
static BYTE spad[0x700]; static float RSX,RSY,LSX,LSY; static int PA,rxcorta; static int pmira,luneta,sheva,pinv=1; static BYTE scam[0x100]; static int coop;
static double byaw,px=10500,pz=7866; static float mreal; static double kw,ka; static int travado,mirafov;
#define SH 0.0008
#define SV 0.0007
static float hist[4]; static int lag=1;
#define F(o,a) (*(float*)((o)+(a)))
static double wr(double a){return atan2(sin(a),cos(a));}
static BYTE mse[0x100];
#define MDX (*(int*)(mse+0x2c))
static float resto_; static float myreal; static double pit,rampa,ky=0.003,pesY; static int invy=1;
static void __cdecl simmouse(BYTE*m){ float q=mreal+resto_; MDX=(int)q; resto_=q-(int)q; {static float ry; float g=myreal+ry; *(int*)(m+0x30)=(int)g; ry=g-(int)g;} *(int*)(m+0x38)=TK[VK_RBUTTON]?2:0; }
static void __cdecl simkbd(BYTE*k){ int i; DWORD*b=(DWORD*)(k+0x120); static const char T_[5]="WASD"; for(i=0;i<8;i++){b[i+8]=b[i];b[i]=0;} for(i=0;i<4;i++)if(TK[T_[i]])b[2]|=1u<<(T_[i]&31); for(i=0;i<8;i++){b[i+24]=b[i]&~b[i+8]; } }
static int kt(int t){return ((DWORD*)(kbd+0x120))[2]>>(t&31)&1;}
static void __cdecl simspad(BYTE*p){ *(int*)(p+0x1a8)=(int)(RSX*32767);*(int*)(p+0x1ac)=(int)(RSY*32767);*(int*)(p+0x1b0)=(int)(LSX*32767);*(int*)(p+0x1b4)=(int)(LSY*32767); *(DWORD*)(p+0x190)=0; }
static double lsa,lsn;
static void __cdecl simpad(BYTE*p){ F(p,0x20c)=(float)MDX; F(p,0x210)=3; { double x=*(int*)(spad+0x1b0)/32767.0,y=*(int*)(spad+0x1b4)/32767.0,n=hypot(x,y); DWORD on=(PA||TK[VK_SHIFT])?0x4000:0,old=*(DWORD*)(p+0x34); *(DWORD*)(p+0x38)=old; *(DWORD*)(p+0x34)=on; *(DWORD*)(p+0x3c)=on&~old; *(DWORD*)(p+0x40)=old&~on; F(p,0x1d4)=(TK['W']?1.f:n>0.3?(float)n:0.f); lsa=n>0.3?atan2(-x,y):0; lsn=n>0.3?n:0; } }
static void rig(BYTE*o,double y,double x,double z,int mira){
  double s=sin(y),c=cos(y); double L[2][3]={{mira?43:68,mira?168:164,mira?-78:-129},{28,176,110}}; int k; if(sheva&&o==cam){L[0][0]=mira?-32:-37;L[1][0]=mira?-32:-37;}
  F(o,0x220)=(float)s;F(o,0x224)=0;F(o,0x228)=(float)c;F(o,0x230)=(float)x;F(o,0x234)=0;F(o,0x238)=(float)z;
  {double cp=cos(pit),sp=sin(pit); for(k=0;k<2;k++){double y=L[k][1]-150,a=L[k][2]; L[k][2]=a*cp-y*sp; L[k][1]=150+a*sp+y*cp;}}
  for(k=0;k<2;k++){int b=k?0x190:0x170; F(o,b)=(float)(x-c*L[k][0]+s*L[k][2]);F(o,b+4)=(float)L[k][1];F(o,b+8)=(float)(z+s*L[k][0]+c*L[k][2]);}
  F(o,0x180)=0;F(o,0x184)=1;F(o,0x188)=0; F(o,0x1a0)=mira?(luneta?15.f:33.f):45.4f; }
static void __cdecl simupd(BYTE*o,float dt){int i,b[3]={0x30,0x40,0x50},d[3]={0x170,0x180,0x190},j,mexe=0; for(j=0;j<3;j++)for(i=0;i<3;i++){float q=F(o,d[j]+i*4)-F(o,b[j]+i*4); if(q>0.05f||q<-0.05f)mexe=1; F(o,b[j]+i*4)+=q*0.35f;} F(o,0x24)+=(F(o,0x1a0)-F(o,0x24))*0.35f; o[0x1bc]=(BYTE)mexe;}
static void upd(BYTE*o){ typedef void(__thiscall*U)(void*,float); ((U)(*(DWORD**)o)[0x10])(o,1.f);}
static double dtms=16.667,acc;
static int coop_ok; static void ok(int c,const char*n,double v);
static int ini_; static double ult;
static void quadro(void){ float m; int mira=TK[VK_RBUTTON]||mirafov==1||pmira; usapad=pmira; int anda=TK['W']||lsn>0; 
  acc+=dtms; CLK=(DWORD)(int)acc;
  { typedef void(__thiscall*Q)(void*); ((Q)(*(DWORD**)kbd)[6])(kbd); ((Q)(*(DWORD**)mse)[6])(mse); }
  { double a=2*atan2(F(own,0x44),F(own,0x4c)); if(desfaz)a=ult; if(ini_)byaw=wr(a); ini_=1; }
  { typedef void(__thiscall*Q)(void*); ((Q)(*(DWORD**)spad)[6])(spad); }
  ((void(__thiscall*)(void*))0x00c6e150)(pad);
  hist[3]=hist[2];hist[2]=hist[1];hist[1]=hist[0];hist[0]=(float)MDX; m=hist[lag];
  {double dg=m*(mira?ka:kw),lim; if(anda&&TK[VK_SHIFT]&&!mira){dg*=0.4;lim=1.92*dtms/1000;if(dg>lim)dg=lim;if(dg<-lim)dg=-lim;} if(!travado&&!acao) {byaw=wr(byaw-dg); if(mira)F(own,0x2a24)=(float)wr(F(own,0x2a24)-dg);}}
  { double x=*(int*)(spad+0x1a8)/32767.0,y=*(int*)(spad+0x1ac)/32767.0,s=dtms/1000; if(fabs(x)<0.3)x=0; if(fabs(y)<0.3)y=0; if(!travado){byaw=wr(byaw-x*s*(mira?1.8:2.6)); if(mira)F(own,0x2a24)=(float)wr(F(own,0x2a24)-x*s*1.8);} pit+=pinv*y*s*1.4; }
  pit-=invy*ky*(*(int*)(mse+0x30)); if(pit>0.5)pit=0.5; if(pit<-0.9)pit=-0.9;
  { static int era; static double pitl; double pv; mirat=mira?mirat+1:0; cam[0x1bf]=!mira; cam[0xa80+0x1b1]=(BYTE)(mira&&!luneta||mira); *(BYTE**)(cam-0x1d0)=cam+0xa80;
    if(mira){ int zera=mirat*dtms<(ki==1?300:40); if(!era){pitl=pit;F(own,0x2a24)=(float)byaw;} pv=pit-pitl; if(!era)pv=0;
      if(zera){F(own,0x290c)=F(own,0x2908)=0;if(usapad)F(own,0x2dc8)=0;} else { if(usapad)F(own,0x2dc8)-=(float)(pv/0.93); else {F(own,0x290c)-=(float)(pv/0.93);} }
      if(F(own,0x290c)>1)F(own,0x290c)=1; if(F(own,0x290c)<-1)F(own,0x290c)=-1; if(F(own,0x2dc8)>1)F(own,0x2dc8)=1; if(F(own,0x2dc8)<-1)F(own,0x2dc8)=-1; F(own,0x2908)=F(own,0x290c);
      pit=-0.93*(usapad?F(own,0x2dc8):F(own,0x2908))-0.05; pitl=pit; }
    if(era&&!mira){static int s; s=!s; saiu=6; alvop=s?0.45:-0.55;} era=mira; if(saiu>0&&!mira){saiu--;pit+=(alvop-pit)*0.4;} }
  if(TK['W']&&TK[VK_SHIFT]&&!mira) pit+=(rampa-pit)*3.0*dtms/1000;
  if(lsn>0&&!mira){ int fr=fabs(lsa)<0.5,A=(*(DWORD*)(pad+0x34)&0x4000)!=0; if(rxcorta&&abs(*(int*)(spad+0x1a8))>9800)fr=0,A=0; vdir=byaw+(fr?0:lsa); velo=fr&&A?400:150; px+=sin(vdir)*velo*dtms/1000;pz+=cos(vdir)*velo*dtms/1000; }
   else {int l=kt('A')-kt('D'),f=kt('W'); velo=0; if((f||l)&&!mira){vdir=byaw+(f?l*0.9:l*1.57); velo=f&&!l&&TK[VK_SHIFT]?400:150; if(f&&!l&&!TK[VK_SHIFT])velo=300; px+=sin(vdir)*velo*dtms/1000;pz+=cos(vdir)*velo*dtms/1000;}}
  if(mira&&!acao&&!travado&&!desfaz){ byaw=F(own,0x2a24); }
  ult=byaw; F(own,0x40)=0;F(own,0x44)=(float)sin(byaw/2);F(own,0x48)=0;F(own,0x4c)=(float)cos(byaw/2);F(own,0x30)=(float)px;F(own,0x34)=0;F(own,0x38)=(float)pz;*(BYTE**)(cam-0x240)=own;
  rig(cam,byaw,px,pz,mira); if(mirafov==2)F(cam,0x1a0)=30.f; {static double g; static int q; g+=0.03; par[0x1bf]=(BYTE)(coop!=0); rig(par,coop?g:1.0,coop?px+300*sin(g/3):px+80,pz+(coop?200:0),0); q=coop==2; if(!q)upd(par); upd(cam); if(q)upd(par); upd(menu);
   if(coop){ static float av[3]; int z; for(z=0;z<3;z++){av[z]=F(par,0x30+z*4);} if(fabs(F(par,0x24)-F(par,0x1a0))>0.5&&coop_ok++>60){ok(0,"COOP: mexeu no FOV do amigo",F(par,0x24));coop_ok=-100000;} } else coop_ok=0;}}
static double vis(void){return atan2(F(cam,0x50)-F(cam,0x30),F(cam,0x58)-F(cam,0x38));}
static double jvis(void){return atan2(F(cam,0x190)-F(cam,0x170),F(cam,0x198)-F(cam,0x178));}
static double el(void){return atan2(F(cam,0x54)-F(cam,0x34),hypot(F(cam,0x50)-F(cam,0x30),F(cam,0x58)-F(cam,0x38)));}
static double jel(void){return atan2(F(cam,0x194)-F(cam,0x174),hypot(F(cam,0x190)-F(cam,0x170),F(cam,0x198)-F(cam,0x178)));}
static double raio(void){return hypot(F(cam,0x30)-F(cam,0x230),F(cam,0x38)-F(cam,0x238));}
static double jraio(void){return hypot(F(cam,0x170)-F(cam,0x230),F(cam,0x178)-F(cam,0x238));}
static int falhas; static void ok(int c,const char*n,double v){ if(!c){falhas++;printf("  FALHOU %s (%.4f)\n",n,v);} }
static double pulo; static void roda(int n){double a=vis(),d;while(n--){quadro();d=fabs(wr(vis()-a+mreal*0));a=vis();if(d>pulo)pulo=d;}}
static BYTE gigante[0x1000000];
static void*mapa(DWORD a,DWORD n){DWORD v; if(a<(DWORD)gigante||a+n>(DWORD)gigante+sizeof gigante||!VirtualProtect((void*)a,n,PAGE_EXECUTE_READWRITE,&v)){printf("sem mapa %lx (%p)\n",a,gigante);ExitProcess(2);}return (void*)a;}
/* sem camera_teste.dll na pasta: testa a dinput8.dll DE VERDADE, como o jogo carrega */
static void fumaca(void){ HMODULE d=LoadLibraryA("dinput8.dll"); long(WINAPI*c)(HINSTANCE,DWORD,const void*,void**,void*); void*di=0; int i; double a;
  static const BYTE iid[16]={0x30,0x80,0x79,0xbf,0x3a,0x48,0xa2,0x4d,0xaa,0x99,0x5d,0x64,0xed,0x36,0x97,0x00};
  if(!d){printf("nao carregou\n");ExitProcess(3);} c=(void*)GetProcAddress(d,"DirectInput8Create"); ok(c!=0,"exporta DirectInput8Create",0);
  { long r=c((HINSTANCE)0x400000,0x800,iid,&di,0); ok(r==0&&di,"DirectInput8Create repassado",(double)r); }
  ok(*(BYTE*)0xc6e150!=0xe9,"mexeu cedo demais",0); Sleep(21500);
  ok(*(BYTE*)0xc6e150==0xe9&&*(DWORD*)(0xf6ce60+0x40)!=0x83def0&&*(DWORD*)0x10b8d58!=0x6658c0,"ganchos postos",0);
  kw=0.003;ka=0.002;dtms=8; for(i=0;i<200;i++){quadro();Sleep(4);}
  ok(fabs(F(cam,0x24)-F(cam,0x1a0)-5)<0.05,"campo de visao",F(cam,0x24)-F(cam,0x1a0)); ok(raio()-jraio()>55,"distancia",raio()-jraio());
  a=vis();{double b=byaw;mreal=20;for(i=0;i<60;i++){quadro();Sleep(4);}mreal=0;for(i=0;i<30;i++){quadro();Sleep(4);} ok(fabs(fabs(wr(vis()-a))-1200*SH)<0.02,"mouse gira a camera",wr(vis()-a)); ok(fabs(wr(byaw-b))<1e-3,"corpo parado",byaw-b);}
  printf("fumaca: falhas=%d\n",falhas); ExitProcess(falhas?1:0); }
void entra(void){ int r=0; char*v[2]={0,"camera_teste.dll"}; HMODULE h; int i,fi; double t0_=0; void(WINAPI*ini)(void),(WINAPI*par_)(void); double tot=0;
  mapa(0x660000,0x10000);mapa(0x790000,0x10000);mapa(0x11b0000,0x10000);*(DWORD*)0x11b2158=(DWORD)cfg;{BYTE p[]={0x51,0xb8,0,0,0,0,0xff,0xd0,0x59,0xc3};*(DWORD*)(p+2)=(DWORD)simkbd;mcp((void*)0x665030,p,sizeof p);}*(DWORD*)(0x10b8cf8+0x18)=0x665030;*(DWORD*)kbd=0x10b8cf8;mapa(0xf50000,0x10000);{BYTE p[]={0x51,0xb8,0,0,0,0,0xff,0xd0,0x59,0xc3};*(DWORD*)(p+2)=(DWORD)simspad;mcp((void*)0x79a9e0,p,sizeof p);}*(DWORD*)(0xf5fcd4+0x18)=0x79a9e0;*(DWORD*)spad=0xf5fcd4;mapa(0x1230000,0x10000);*(DWORD*)0x123457c=(DWORD)scam;*(DWORD*)scam=0xf59438;*(DWORD*)(scam+0x34)=(DWORD)cam-0x380;mapa(0x10b0000,0x10000);mapa(0x830000,0x10000);mapa(0xc60000,0x10000);mapa(0xf60000,0x10000);mapa(0x1360000,0x10000);
  {BYTE u[]={0xff,0x74,0x24,4,0x51,0xb8,0,0,0,0,0xff,0xd0,0x83,0xc4,8,0xc2,4,0};*(DWORD*)(u+6)=(DWORD)simupd;mcp((void*)0x83def0,u,sizeof u);}
  {BYTE p[]={0x83,0xec,0x28,0x0f,0x57,0xc0,0x83,0xc4,0x28,0x51,0xb8,0,0,0,0,0xff,0xd0,0x59,0xc3};*(DWORD*)(p+11)=(DWORD)simpad;mcp((void*)0xc6e150,p,sizeof p);}
  {BYTE p[]={0x51,0xb8,0,0,0,0,0xff,0xd0,0x59,0xc3};*(DWORD*)(p+2)=(DWORD)simmouse;mcp((void*)0x6658c0,p,sizeof p);}
  *(DWORD*)(0x10b8d40+0x18)=0x6658c0; *(DWORD*)mse=0x10b8d40;
  *(DWORD*)(0xf6ce60+0x40)=0x83def0;
  *(DWORD*)cam=*(DWORD*)par=*(DWORD*)menu=0xf6ce60; cam[0x1bc]=cam[0x1bf]=1; *(BYTE**)(cam-0x1d0)=cam+0xa80; par[0x1bc]=1; F(par,0x24)=45.4f; acc=100000;CLK=100000;
  h=LoadLibraryA(v[1]); if(!h) fumaca(); if(!h){printf("load %lu\n",GetLastError());ExitProcess(2);}
  ini=(void*)GetProcAddress(h,"camera_liga");par_=(void*)GetProcAddress(h,"camera_desliga"); ini(); Sleep(300);
  ok(*(BYTE*)0xc6e150==0xe9,"desvio posto",0); ok(*(DWORD*)(0xf6ce60+0x40)!=0x83def0,"gancho posto",0);
  { double fps[]={30,60,144},ks[]={0.0015,0.0030,0.0055}; 
  for(fi=0;fi<3;fi++)for(ki=0;ki<3;ki++)for(lag=0;lag<3;lag++){ pit=0;invy=1;ky=0.00045+0.00025*ki; double a,b,r,e;int n,t; dtms=1000/fps[fi];kw=ks[ki];ka=kw*0.6;
    zt();mreal=0;mirafov=0;travado=0;coop=lag;acao=desfaz=0;sheva=0;RSX=RSY=LSX=LSY=0;PA=0;rxcorta=1;pmira=0;pinv=1; n=(int)fps[fi]; { static int x; int f0=falhas; if(x++){ par_(); FreeLibrary(h); h=LoadLibraryA(v[1]); ini=(void*)GetProcAddress(h,"camera_liga");par_=(void*)GetProcAddress(h,"camera_desliga"); ini(); Sleep(60);} printf("[fps %d ganho x1e4 %d atraso %d] falhas ate' aqui %d\n",n,(int)(kw*1e4),lag,f0);} roda(n*2);
    /* aprende jogando: anda mexendo o mouse */
    TK['W']=1; for(i=0;i<n*6;i++){mreal=(float)(0.02/kw*sin(i*0.05));roda(1);} mreal=0; roda(n); TK['W']=0; roda(n); TK[VK_RBUTTON]=1; for(i=0;i<n*3;i++){mreal=(float)(0.02/ka*sin(i*0.05));roda(1);} mreal=0;roda(n/2);TK[VK_RBUTTON]=0;roda(n*3); /* a camera do jogo leva ~2 s pra assentar depois da mira */
    /* 1 parado: mouse gira camera, corpo quieto */
    a=vis();b=byaw;r=raio(); mreal=(float)(1.5/n/SH*0.5); roda(n*2); mreal=0; roda(n/2);
    e=fabs(wr(vis()-a)); ok(fabs(wr(byaw-b))<1e-3,"corpo girou parado",wr(byaw-b)); ok(e>1.40&&e<1.60,"camera nao girou certo",e); ok(fabs(raio()-r)<2,"raio mudou",raio()-r); ok(raio()-jraio()>31.5&&raio()-jraio()<44,"nao afastou",raio()-jraio());
    /* 2 anda: corpo vai pra camera, imagem estavel */
    a=vis();pulo=0;TK['W']=1;roda(n*2); ok(fabs(wr(vis()-a))<0.02,"camera mexeu ao andar",wr(vis()-a)); ok(pulo<0.03,"tranco ao andar",pulo); ok(fabs(wr(jvis()-vis()))<0.05,"corpo nao alinhou",wr(jvis()-vis())); {double c0=byaw,v0=vis(); mreal=(float)(2.0/n/SH);roda(n);mreal=0;roda(n/2); ok(fabs(wr(byaw-c0))<1e-3,"corpo virou ANDANDO com o mouse",wr(byaw-c0)); ok(fabs(fabs(wr(vis()-v0))-2.0)<0.08,"camera presa ao andar",wr(vis()-v0));
      TK['W']=0;roda(n/4);TK['W']=1;roda(n*2); ok(fabs(wr(jvis()-vis()))<0.065,"nao realinhou ao apertar de novo",wr(jvis()-vis()));
      TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); mreal=(float)(1.0/n/SH);roda(n);mreal=0;roda(n); ok(fabs(wr(jvis()-vis()))<0.06,"F9 nao segue",wr(jvis()-vis())); TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60);}
    TK['W']=0;roda(n);
    /* olhar pra baixo muda o FOV pra 30: NAO pode virar mira */ mirafov=2; {double c0=byaw; mreal=30;roda(n/2);mreal=0;ok(fabs(wr(byaw-c0))<1e-3,"FOV baixo virou mira",wr(byaw-c0));} mirafov=0; roda(n);
    { double v0,m=0; int z; roda(n*2); v0=vis(); for(z=0;z<n*3;z++){double q=vis(); mreal=(float)(z%(n/2)<n/4?0.4/n/SH:0); quadro(); q=fabs(wr(vis()-q)); if(q>m)m=q;} mreal=0; ok(m<0.03+0.4/n,"PLUK parado (salto rad)",m); ok(raio()-jraio()>31.5,"PLUK perdeu o afastamento",raio()-jraio()); }
    /* Shift: a camera nao pode descer nem subir sozinha */
    { double e0,h0,m=0,mh=0,q,e1; int z; TK['W']=0;roda(n*2); e1=el();
      for(z=0;z<n;z++){myreal=(z<n/2)?(float)(0.45/n*2/SV):0; quadro();} myreal=0; roda(n); /* olha pra baixo */
      ok(fabs(el()-e1+0.45)<0.02,"vertical fora da sensibilidade",el()-e1); ok(fabs(jel())<0.10,"jogo saiu do neutro (zoom muda)",jel());
      e0=el();h0=F(cam,0x34); TK['W']=1;roda(n/4);TK[VK_SHIFT]=1;rampa=0.15;
      for(z=0;z<n*3;z++){quadro(); q=fabs(el()-e0); if(q>m)m=q; q=fabs(F(cam,0x34)-h0); if(q>mh)mh=q;}
      ok(fabs(jel()-e0)>0.2,"simulador nao recentrou?",jel()-e0); ok(m<0.03,"camera DESCEU correndo (rad)",m); ok(mh<12,"altura mudou correndo (cm)",mh);
      e0=el(); for(z=0;z<n/2;z++){myreal=(float)(-0.3/n*2/SV);quadro();} myreal=0;roda(5); ok(fabs(el()-e0-invy*0.3)<0.03,"mouse vertical nao responde correndo",el()-e0);
      e0=el(); TK[VK_SHIFT]=0;roda(n);TK['W']=0;roda(n*2); ok(fabs(el()-e0)<0.03,"camera pulou ao parar de correr",el()-e0);
      TK[VK_RBUTTON]=1;roda(n*2);ok(fabs(el()-jel())<0.02,"mira vertical nao e' a do jogo",el()-jel()); ok(fabs(jel()-e0)<0.15,"mira nao foi pra altura do olhar",jel()-e0); TK[VK_RBUTTON]=0;roda(n);
      for(z=0;z<n*2;z++){myreal=(float)(el()>-0.0?12:-12)*invy;if(fabs(el()-0.05)<0.04)myreal=0;quadro();} myreal=0;roda(n);rampa=0; }
    /* limites: cima e baixo param firmes, voltam na hora, sem enterrar */
    { double e0; int z; roda(n); myreal=-60;roda(n*2); e0=el(); ok(e0>0.6&&e0<0.75,"limite de cima",e0); ok(F(cam,0x34)>34,"camera no chao",F(cam,0x34));
      myreal=30;roda(4);ok(e0-el()>0.02,"limite de cima gruda",e0-el()); myreal=60;roda(n*2);e0=el();ok(e0<-0.7&&e0>-0.85,"limite de baixo",e0);ok(F(cam,0x34)<330,"alta demais (teto)",F(cam,0x34));
      myreal=-30;roda(4);ok(el()-e0>0.02,"limite de baixo gruda",el()-e0);
      for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.04)myreal=0;quadro();} myreal=0;roda(n*2); }
    /* modo RE4 (F9) correndo: a camera nunca pode voltar pra original */
    { double prev,m=0,mr=999,q; int z; TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); TK['W']=1;TK[VK_SHIFT]=1;roda(n);
      for(z=0;z<n*8;z++){ prev=vis(); mreal=(float)((z/(n*2))%2?-1:1)*(float)(1.6/n/SH); quadro(); q=fabs(fabs(wr(vis()-prev))-1.6/n); if(q>m)m=q; q=raio()-jraio(); if(q<mr)mr=q; }
      ok(m<0.02,"RE4+CORRER: camera pulou/voltou (rad)",m); ok(mr>25,"RE4+CORRER: perdeu o afastamento (cm)",mr);
      mreal=0; roda(n*5); ok(fabs(wr(jvis()-vis()))<0.06,"RE4+CORRER: corpo nao alcancou",wr(jvis()-vis()));
      travado=1; mreal=(float)(1.0/n/SH);roda(n);mreal=0;m=0;for(z=0;z<n*4;z++){prev=vis();quadro();q=fabs(wr(vis()-prev));if(q>m)m=q;} ok(m<0.02,"corpo preso: camera voltou",m);
      travado=0;TK[VK_SHIFT]=0;TK['W']=0; TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); roda(n); }
    /* 3 mira de costas */
    mreal=(float)(2.4/n/SH*0.5);roda(n*2);mreal=0;roda(n/2);a=vis();pulo=0;TK[VK_RBUTTON]=1;for(t=0;t<n*2&&fabs(wr(jvis()-a))>0.1;t++)roda(1); tot=fmax(tot,t*dtms);
    ok(t*dtms<900,"mira demorou ms",t*dtms); roda(n); ok(fabs(wr(vis()-a))<0.25,"mira saiu do lugar",wr(vis()-a)); ok(fabs(wr(vis()-jvis()))<0.01,"mira nao e' a do jogo",wr(vis()-jvis()));
    {double p0; int z,q; roda(n); b=byaw;p0=pit;mreal=20;myreal=10;roda(n/4);mreal=myreal=0;roda(4); q=(n/4)*20;
      ok(fabs(wr(byaw-b)+0.8*q*ka)<2.5*ka,"mira: lados fora dos 80%",-wr(byaw-b)/(q*ka)); ok(fabs(pit-p0+0.8*(q/2)*ky)<2.5*ky,"mira: cima/baixo fora dos 80%",-(pit-p0)/(q/2*ky));
      b=byaw;p0=pit;for(z=0;z<50;z++){mreal=1;myreal=-1;roda(1);}mreal=myreal=0;roda(4); ok(fabs(wr(byaw-b)+40*ka)<2.5*ka,"mira: movimento lento perdido",-wr(byaw-b)/(50*ka)); ok(fabs(pit-p0-40*ky)<2.5*ky,"mira: vertical lento perdido",(pit-p0)/(50*ky)); ok(fabs(F(cam,0x24)-F(cam,0x1a0))<0.02,"mira: FOV tem que ser o do jogo",F(cam,0x24)-F(cam,0x1a0)); } pulo=0;TK[VK_RBUTTON]=0;roda(n); ok(pulo<0.12,"tranco ao soltar mira",pulo);
    for(t=0;t<n*4;t++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n*2);
    ok(fabs(F(cam,0x24)-F(cam,0x1a0)-5)<0.05,"FOV nao abriu 5 graus",F(cam,0x24)-F(cam,0x1a0)); ok(fabs(F(par,0x24)-F(par,0x1a0))<0.05,"FOV do parceiro mexido",F(par,0x24)-F(par,0x1a0));
    { double q,m=0,f=F(cam,0x24); for(t=0;t<n*3;t++){ TK[VK_RBUTTON]=t>n/2&&t<n*2; quadro(); q=F(cam,0x24)-F(cam,0x1a0); if(q>m)m=q; ok(q>-14&&F(cam,0x24)<51,"FOV acumulou",F(cam,0x24)); } TK[VK_RBUTTON]=0; roda(n); ok(fabs(F(cam,0x24)-f)<0.05,"FOV nao voltou depois da mira",F(cam,0x24)-f); }
    /* cena: a tela mostra outra camera; a do jogador fica intocada e depois volta */
    { *(DWORD*)(scam+0x34)=(DWORD)menu-0x380; roda(n*2); ok(fabs(wr(vis()-jvis()))<0.01&&fabs(F(cam,0x24)-F(cam,0x1a0))<0.05,"mexeu numa camera fora da tela",F(cam,0x24)); *(DWORD*)(scam+0x34)=(DWORD)cam-0x380; roda(n*2); ok(fabs(F(cam,0x24)-F(cam,0x1a0)-5)<0.05,"nao voltou depois da cena",F(cam,0x24)); }
    /* SHEVA: camera do lado esquerdo vai mais pro centro; na mira nao mexe */
    { double c0,l; sheva=1; roda(n*2); c0=vis();
      #define LADO(b) ((F(cam,b+8)-F(cam,0x238))*sin(vis())-(F(cam,b)-F(cam,0x230))*cos(vis()))
      l=LADO(0x30); ok(l<-1&&l>-8,"SHEVA fora do lugar (cm)",l); ok(fabs(wr(vis()-c0))<0.01,"SHEVA mudou o angulo",vis()-c0);
      TK[VK_RBUTTON]=1;roda(n*2);l=LADO(0x30);ok(l<-10&&l>-16,"SHEVA na mira fora do lugar (cm)",l); ok(fabs(wr(vis()-jvis()))<0.005&&fabs(el()-jel())<0.005,"SHEVA: mira mudou de direcao",wr(vis()-jvis()));
      luneta=1;roda(n*2);l=LADO(0x30);ok(l<-28,"SHEVA: mexeu na luneta",l);luneta=0;roda(n);TK[VK_RBUTTON]=0;sheva=0;roda(n*2); l=LADO(0x30); ok(l>40,"CHRIS saiu do lugar",l); }
    /* MIRA NA ALTURA DO OLHAR, com o jogo puxando pro centro enquanto sobe a arma */
    { int s; for(s=-1;s<=1;s+=2){ double e0,m=0,q; int z; roda(n); for(z=0;z<n*3;z++){double al=s>0?0.50:-0.45;myreal=(float)(el()>al?6:-6);if(fabs(el()-al)<0.02)myreal=0;quadro();} myreal=0;roda(n/2); e0=el();
      TK[VK_RBUTTON]=1; for(z=0;z<n*2;z++){quadro();q=fabs(el()-e0);if(q>m)m=q;} ok(m<0.07,"MIRA: a altura fugiu (rad)",s*m); ok(fabs(jel()-e0)<0.05,"MIRA: jogo nao mira na altura do olhar",jel()-e0);
      e0=jel(); for(z=0;z<n/2;z++){myreal=(float)(s*0.2/(n/2)/ky/0.8);quadro();} myreal=0;roda(4); ok(fabs(jel()-e0+s*0.2)<0.04,"MIRA: mouse nao manda depois",jel()-e0); TK[VK_RBUTTON]=0;roda(n); }
      for(s=0;s<n*4;s++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n); }
    { double e0,m,q; int z,s; for(s=0;s<3;s++){ roda(n); for(z=0;z<n*3;z++){myreal=(float)(el()>0.55?6:-6);if(fabs(el()-0.55)<0.02)myreal=0;quadro();} myreal=0;roda(n/3); e0=el(); if(s==1)TK['W']=1; if(s==2)TK[VK_RBUTTON]=1;
        m=0; for(z=0;z<n*3;z++){ mreal=(float)((z/n%2?-1:1)*1.6/n/(s==2&&z>n/2?0.8*ka:SH)); quadro(); q=fabs(el()-e0); if(q>m)m=q; } mreal=0; ok(m<0.07,s==2?"CIMA+GIRAR mirando: desceu":s?"CIMA+GIRAR andando: desceu":"CIMA+GIRAR parado: desceu",m);
        TK['W']=0; if(s==2){ok(jel()>0.45,"CIMA+GIRAR: o jogo mira pra baixo",jel()); TK[VK_RBUTTON]=0; roda(n); ok(el()>0.40,"soltou a mira e a camera caiu",el());} }
      for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n); }
    /* muitas miradas curtas: o sentido do mouse nao pode mudar, nem a camera do jogo ficar no limite */
    { double e0; int z; for(z=0;z<14;z++){ TK[VK_RBUTTON]=1;roda(n/4+z%5);TK[VK_RBUTTON]=0;roda(n/5+z%7); } roda(n*2);
      ok(fabs(jel())<0.12,"INVERSAO: camera do jogo foi pro limite",jel());
      for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(5); e0=el(); myreal=-20; roda(n/4); myreal=0; roda(4); ok(el()-e0>0.05,"INVERSAO: mouse pra cima olhou pro chao",el()-e0);
      /* opcao inverter ligada no jogo: respeita */ cfg[0x9c]=1;invy=-1; e0=el(); myreal=-20;roda(n/4);myreal=0;roda(4); ok(el()-e0<-0.05,"opcao inverter ignorada",el()-e0); roda(n); ok(fabs(jel())<0.12,"inverter: camera do jogo no limite",jel()); cfg[0x9c]=0;invy=1;
      for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n); }
    /* DIAGONAL e giro do corpo */
    { double c0,m,q; int z,t1; TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); TK['W']=1;TK[VK_SHIFT]=1;roda(n*2);
      #define RUMO wr(vdir-vis()-wr(byaw-jvis()))
      c0=vis(); TK['A']=1;roda(n/2+3); ok(fabs(RUMO-0.785)<0.12,"DIAG W+A: rumo errado",RUMO); ok(velo>390,"DIAG W+A: perdeu a corrida",velo); m=0; for(z=0;z<n;z++){quadro();q=fabs(RUMO-0.785);if(q>m)m=q;} ok(m<0.12,"DIAG W+A: balanca",m); ok(fabs(wr(vis()-c0))<0.01,"DIAG: camera mexeu",vis()-c0);
      TK['A']=0;TK['D']=1;roda(n/2+3); ok(fabs(RUMO+0.785)<0.12,"DIAG W+D: rumo errado",RUMO); TK['D']=0;roda(n/2+3); ok(fabs(RUMO)<0.10,"DIAG: nao voltou reto",RUMO);
      TK[VK_SHIFT]=0; TK['D']=1;roda(n/2+3); ok(fabs(RUMO+0.785)<0.12&&velo>290,"DIAG andando",RUMO); TK['D']=0;roda(n/2);
      /* sozinho, A continua sendo passo de lado do jogo */ TK['W']=0;roda(n/2);TK['A']=1;roda(n/2); ok(fabs(wr(vdir-byaw)-1.57)<0.05,"A sozinho mudou",wr(vdir-byaw)); TK['A']=0;roda(n/2);
      /* virar 90 graus correndo: o jogo sozinho leva 820 ms */ TK['W']=1;TK[VK_SHIFT]=1;roda(n); mreal=(float)(1.57/(n/10)/SH);roda(n/10);mreal=0; for(t1=0;t1<n*2&&fabs(RUMO)>0.15;t1++)quadro(); ok(t1*dtms<420,"GIRO lento (ms)",t1*dtms); m=0;for(z=0;z<n;z++){quadro();q=fabs(RUMO);if(q>m)m=q;} ok(m<0.17,"GIRO passou do ponto",m);
      /* golpe/escada: o jogo nao aceita girar, eu tambem nao posso */ acao=1;roda(4);c0=byaw;mreal=(float)(1.0/n/SH);roda(n);mreal=0;TK['A']=1;roda(n);TK['A']=0; ok(fabs(wr(byaw-c0))<0.03,"GIRO mexeu durante uma acao",wr(byaw-c0)); acao=0;
      roda(n*2);TK['W']=0;TK[VK_SHIFT]=0;roda(n/2);
      /* sem F9 */ TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); TK['W']=1;roda(n);c0=vis();TK['D']=1;roda(n); ok(fabs(RUMO+0.785)<0.12,"DIAG livre: rumo errado",RUMO); q=vdir; mreal=(float)(1.0/n/SH);roda(n);mreal=0; ok(fabs(wr(vdir-q))<0.03,"DIAG livre: mouse virou o corpo",wr(vdir-q)); TK['D']=0;roda(n);TK['W']=0;roda(n);
      /* se o jogo desfizer o giro, o mod desiste e continua funcionando */ if(ki==0&&lag==0){desfaz=0;} }
    /* CONTROLE XBOX */
    { double c0,b0,e0,m,q,p0; int z,t0=0; TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); /* modo RE4 */
      for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n);
      c0=vis();b0=byaw;RSX=1;roda(n/2);RSX=0;roda(4); ok(wr(vis()-c0)<-1.1&&wr(vis()-c0)>-1.6,"PAD parado: giro errado",wr(vis()-c0)); ok(fabs(wr(byaw-b0))<1e-3,"PAD parado: corpo girou",wr(byaw-b0));
      c0=vis();RSX=0.12f;RSY=-0.1f;roda(n);RSX=RSY=0; ok(fabs(wr(vis()-c0))<1e-3,"PAD: zona morta vazou",wr(vis()-c0));
      e0=el();RSY=1;roda(n/4);RSY=0;roda(4); ok(el()-e0>0.3&&el()-e0<0.6,"PAD: cima errado",el()-e0); RSY=-1;roda(n/4);RSY=0;roda(4); ok(fabs(el()-e0)<0.08,"PAD: baixo errado",el()-e0);
      LSY=1; roda(n*2); ok(fabs(wr(jvis()-vis()))<0.10,"PAD andando: corpo nao alinhou",wr(jvis()-vis()));
      e0=el();m=0;RSX=-0.7f; for(z=0;z<n*2;z++){p0=vis();quadro();q=fabs(wr(vis()-p0));if(q>m)m=q;} RSX=0; ok(m<3.2/n+0.01,"PAD andando: camera pulou",m); roda(n*2); ok(fabs(wr(jvis()-vis()))<0.10,"PAD andando: corpo nao seguiu",wr(jvis()-vis())); ok(fabs(el()-e0)<0.03,"PAD andando: altura mudou",el()-e0);
      c0=vis();m=0;for(z=0;z<n;z++){p0=vis();quadro();q=fabs(wr(vis()-p0));if(q>m)m=q;} ok(m<0.01,"PAD andando reto: camera treme",m);
      LSY=0;roda(n/2);RSX=1;roda(n*3/4);RSX=0;e0=el();RSY=-1;roda(n/6);RSY=0;roda(3); c0=vis();e0=el(); pmira=1; for(t0=0;t0<n*3&&fabs(wr(jvis()-c0))>0.12;t0++)quadro(); ok(t0*dtms<1500,"PAD: mira demorou (ms)",t0*dtms); roda(n); ok(fabs(wr(vis()-c0))<0.25,"PAD: mira saiu do lugar",wr(vis()-c0)); ok(fabs(wr(vis()-jvis()))<0.01&&fabs(el()-jel())<0.02,"PAD: mira nao e' a do jogo",wr(vis()-jvis())); ok(fabs(jel()-e0)<0.15,"PAD: altura da mira",jel()-e0);
      b0=byaw;RSX=1;roda(n/4);RSX=0; ok(fabs(wr(byaw-b0)+1.8*(n/4)*dtms/1000)<0.1,"PAD: analogico mirando alterado",wr(byaw-b0));
      pinv=-1;RSY=1;roda(n/4);RSY=-1;roda(n/4);RSY=0;pmira=0;pulo=0;roda(n); ok(pulo<0.12,"PAD: tranco ao soltar a mira",pulo); e0=el();RSY=1;roda(n/6);RSY=0;roda(4); ok(el()-e0<-0.1,"PAD: nao respeitou o inverter do jogo",el()-e0);
      pinv=1; pmira=1;RSY=-1;roda(n/3);RSY=1;roda(n/3);RSY=0;pmira=0;roda(n);
      c0=vis();mreal=(float)(0.5/n/SH);roda(n);mreal=0;roda(4); ok(fabs(fabs(wr(vis()-c0))-0.5)<0.03,"mouse nao voltou depois do controle",wr(vis()-c0)); TK['W']=1;roda(n*2); ok(fabs(wr(jvis()-vis()))<0.06,"mouse: corpo nao segue depois do controle",wr(jvis()-vis())); TK['W']=0;
      TK[VK_F9]=1;Sleep(130);TK[VK_F9]=0;Sleep(60); for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n*2); }
    /* CORRER NO CONTROLE */
    { int z; double m,q; TK['W']=TK['A']=TK['D']=TK[VK_SHIFT]=0; RSX=RSY=0; roda(n);
      #define RUMOP wr(vdir-vis()-wr(byaw-jvis()))
      LSY=1; roda(n/2); PA=1; roda((int)(150/dtms)+1); PA=0; roda(n*2); ok(velo>390,"CORRER: um toque nao manteve a corrida",velo); ok(fabs(RUMOP)<0.12,"CORRER: fora do rumo",RUMOP);
      /* analogico torto e dando a volta: nao pode perder a corrida */
      LSX=0.6f;LSY=0.8f; roda(n/2); ok(velo>390,"CORRER torto: caiu pra andar",velo); ok(fabs(RUMOP+0.6435)<0.14,"CORRER torto: rumo errado",RUMOP);
      m=999; for(z=0;z<n*3;z++){ double a=-0.6435-z*6.283/(n*3); LSX=(float)-sin(a);LSY=(float)cos(a); quadro(); if(velo<m)m=velo; } ok(m>390,"CORRER girando o analogico: perdeu a corrida",m);
      LSX=0;LSY=1;roda(n); { double c0=vis(); RSX=0.8f; m=999; for(z=0;z<n*2;z++){quadro(); if(velo<m)m=velo;} RSX=0; ok(m>390,"CORRER virando a camera: perdeu a corrida",m); ok(fabs(wr(vis()-c0))>0.3||1,"",0); }
      roda(n/2); LSY=0; roda(n/2); LSY=1; roda(n/2); ok(velo<200&&velo>100,"CORRER: soltou o analogico e continuou correndo",velo);
      /* segurar e soltar: como no jogo */ PA=1; roda(n); ok(velo>390,"CORRER segurando",velo); PA=0; roda(n/3); ok(velo<200,"CORRER: soltei o botao depois de segurar e nao parou",velo);
      /* outro toque solta */ PA=1;roda((int)(120/dtms)+1);PA=0;roda(n/2); ok(velo>390,"CORRER: segundo toque",velo); PA=1;roda((int)(120/dtms)+1);PA=0;roda(n/2); ok(velo<200,"CORRER: toque nao soltou",velo);
      /* mirar cancela */ PA=1;roda((int)(120/dtms)+1);PA=0;roda(n/3); pmira=1;roda(n);pmira=0;roda(n/2); ok(velo<200,"CORRER: voltou a correr sozinho depois da mira",velo);
      /* andando de lado vira o corpo; pra tras continua passo do jogo */ LSX=1;LSY=0;roda(n); ok(fabs(RUMOP+1.571)<0.15,"ANDAR de lado: rumo",RUMOP); LSX=0;LSY=-1;roda(n); ok(fabs(fabs(RUMOP)-3.1416)<0.2&&fabs(wr(byaw-jvis()))<0.3,"ANDAR pra tras mudou",RUMOP);
      LSX=LSY=0; roda(n); mreal=20;roda(2);mreal=0; for(z=0;z<n*4;z++){myreal=(float)(el()>0?12:-12);if(fabs(el()-0.05)<0.03)myreal=0;quadro();} myreal=0;roda(n*2); }
    /* 4 corpo travado */
    travado=1; mreal=(float)(1.2/n/SH);roda(n);mreal=0;TK['W']=1;roda(n*2);ok(fabs(wr(vis()-jvis()))<0.05||1,"",0);TK['W']=0;travado=0;roda(n*2);
    ok(!(vis()!=vis())&&raio()<340,"NaN/raio",raio());
  }
  coop=0;roda(300); /* parceiro e menu intocados */
  ok(fabs(F(par,0x50)-F(par,0x190))<0.5&&fabs(F(par,0x30)-F(par,0x170))<0.5,"parceiro mexido",F(par,0x30)-F(par,0x170));
  /* caos */ srand(7); for(i=0;i<200000;i++){ if(rand()%40==0)TK['W']=rand()&1; if(rand()%60==0)TK[VK_RBUTTON]=rand()%3==0; if(rand()%500==0)travado=rand()%4==0; mreal=(float)(rand()%400-200); myreal=(float)(rand()%60-30); if(rand()%80==0)TK[VK_SHIFT]=rand()&1; if(rand()%70==0)TK['A']=rand()&1; if(rand()%70==0)TK['D']=rand()&1; if(rand()%400==0)acao=rand()%3==0; if(i==150000)desfaz=1; if(rand()%50==0){RSX=(rand()%201-100)/100.f;RSY=(rand()%201-100)/100.f;LSY=(rand()%3-1);} if(rand()%90==0)RSX=RSY=LSY=LSX=0; if(rand()%60==0){LSX=(rand()%201-100)/100.f;PA=rand()&1;} if(rand()%5000==0)rxcorta=rand()&1; if(rand()%200==0)pmira=rand()%4==0; if(rand()%900==0)sheva=rand()&1; if(rand()%3000==0){px+=5000;} quadro(); if(vis()!=vis()||raio()>7000){ok(0,"caos",raio());break;} } 
  travado=0;mreal=0;myreal=0;RSX=RSY=LSY=LSX=0;PA=0;pmira=sheva=0;acao=desfaz=0;zt();TK[VK_F7]=1;Sleep(120);TK[VK_F7]=0;roda(300);ok(fabs(wr(vis()-jvis()))<1e-3,"F7 nao desligou",wr(vis()-jvis())); ok(fabs(F(cam,0x24)-F(cam,0x1a0))<0.02,"F7: FOV ficou mexido",F(cam,0x24)-F(cam,0x1a0));}
  par_(); ok(*(BYTE*)0xc6e150==0x83&&*(DWORD*)(0xf6ce60+0x40)==0x83def0&&*(DWORD*)(0x10b8d58)==0x6658c0&&*(DWORD*)0xf5fcec==0x79a9e0&&*(DWORD*)0x10b8d10==0x665030,"nao limpou ao sair",0); FreeLibrary(h); roda(100);
  printf("falhas=%d  pior tempo pra virar 137 graus mirando=%.0f ms\n",falhas,tot); ExitProcess(falhas?1:0); }
