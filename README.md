# Câmera moderna para Resident Evil 5 (PC, Steam)

Solta a câmera do personagem, no estilo do Resident Evil 4 Remake: o mouse gira só a câmera, ela não desce quando você corre e fica um pouco mais afastada, com o campo de visão mais aberto.

## Instalar

1. Baixe o **`camera-moderna-re5.zip`** em [Releases](../../releases/latest).
2. Feche o jogo. Na Steam: botão direito no Resident Evil 5 → **Gerenciar** → **Explorar arquivos locais**.
3. Extraia o `dinput8.dll` nessa pasta, do lado do `re5dx9.exe`.
4. Abra o jogo pela Steam. A câmera entra uns **20 segundos** depois de o jogo abrir.

**Linux / Steam Deck (Proton):** coloque também isto nas opções de inicialização do jogo:

```
WINEDLLOVERRIDES="dinput8=n,b" %command%
```

## Controle Xbox

É só ligar o controle: o mod troca sozinho entre controle e teclado/mouse.

- O analógico direito gira a câmera. Ao mirar, ele volta a ser o do jogo.
- Nas opções do jogo, use um tipo de controle em que o **analógico direito vira o personagem**. Nos tipos em que quem vira é o esquerdo, a câmera funciona, mas o corpo não acompanha.
- "Inverter vertical" das opções do jogo é respeitado, depois da primeira vez que você mirar mexendo para cima e para baixo.
- **Correr:** um toque no botão de correr já prende a corrida; ela para quando você solta o analógico, mira ou toca de novo. Segurar o botão também funciona, como no jogo original.
- O personagem anda e corre para onde o analógico esquerdo aponta, em relação à câmera.

## Teclas

| Tecla | O que faz |
|---|---|
| F5 / F6 | afasta / aproxima a câmera |
| F7 | liga / desliga o mod |
| F9 | modo RE4 (o corpo acompanha a câmera ao andar) ou câmera totalmente livre |
| `+` / `-` do teclado numérico | sensibilidade da câmera |

Os ajustes ficam salvos no `camera-moderna.ini`, criado na pasta do jogo. Dá para editar com o jogo fechado:

| Opção | Padrão | O que é |
|---|---|---|
| `distancia_cm` | 70 | centímetros a mais para trás |
| `sensibilidade` | 100 | sensibilidade da câmera, em % |
| `sensibilidade_mira` | 80 | sensibilidade mirando, em % da do jogo |
| `campo_de_visao_extra` | 5 | graus a mais (some ao mirar) |
| `sensibilidade_controle` | 100 | velocidade da câmera no analógico, em % |
| `centralizar_sheva` | 90 | quanto puxa a Sheva para o centro da tela, em % (0 = original) |
| `centralizar_sheva_mira` | 60 | o mesmo, mirando |
| `correr_com_um_toque` | 1 | controle: 1 = um toque mantém a corrida, 0 = só segurando |
| `modo_re4` | 1 | 1 = corpo acompanha a câmera, 0 = câmera livre |

## Opcional: tirar a janela preta

O `Launcher.exe` da pasta `opcional` abre o jogo sem aquela janela preta. Guarde uma cópia do original e coloque este no lugar. O "Verificar integridade dos arquivos" da Steam traz o original de volta.

## Desinstalar

Apague `dinput8.dll` e `camera-moderna.ini` da pasta do jogo.

## Bom saber

- Funciona sozinho ou no coop online: o mod mexe só na câmera que está na sua tela. Cada jogador instala no próprio PC.
- Feito para a versão atual da Steam. Em outra versão do jogo, o mod não acha o que procura e não faz nada.
- **Testado só no Linux, com Proton.** No Windows ainda não foi testado.
- No teclado, o mod espera andar no WASD e correr no Shift.
- W+A e W+D correm na diagonal de verdade (o personagem vira 45° em vez de andar de lado).
- Se você já usa outro mod com `dinput8.dll`, os dois não funcionam juntos.
- O antivírus pode reclamar, porque o mod altera o jogo na memória. O código está todo aqui.
- Encostado numa parede, girando a câmera, às vezes dá para ver através dela.

## Compilar

No Linux, com clang, lld, llvm e os headers do Wine: `./compila.sh`. Testes sem o jogo: `teste/testa.sh` e `teste/testa.sh real`.

Projeto de fã, sem ligação com a Capcom. Nenhum arquivo do jogo está incluído.
