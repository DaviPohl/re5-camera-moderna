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
| `modo_re4` | 1 | 1 = corpo acompanha a câmera, 0 = câmera livre |

## Opcional: tirar a janela preta

O `Launcher.exe` da pasta `opcional` abre o jogo sem aquela janela preta. Guarde uma cópia do original e coloque este no lugar. O "Verificar integridade dos arquivos" da Steam traz o original de volta.

## Desinstalar

Apague `dinput8.dll` e `camera-moderna.ini` da pasta do jogo.

## Bom saber

- Funciona sozinho ou no coop online: o mod mexe só na câmera que está na sua tela. Cada jogador instala no próprio PC; não precisa os dois terem.
- Feito para a versão atual da Steam. Em outra versão do jogo, o mod não acha o que procura e não faz nada.
- **Testado só no Linux, com Proton.** No Windows ainda não foi testado.
- Feito para teclado e mouse, com andar no WASD e correr no Shift. Mexeu no analógico direito do controle, volta a câmera original.
- Se você já usa outro mod com `dinput8.dll`, os dois não funcionam juntos.
- O antivírus pode reclamar, porque o mod altera o jogo na memória. O código está todo aqui.
- Encostado numa parede, girando a câmera, às vezes dá para ver através dela.

## Compilar

No Linux, com clang, lld, llvm e os headers do Wine: `./compila.sh`. Testes sem o jogo: `teste/testa.sh` e `teste/testa.sh real`.

Projeto de fã, sem ligação com a Capcom. Nenhum arquivo do jogo está incluído.
