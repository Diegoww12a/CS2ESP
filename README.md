# CS2 ESP + Aimbot External — Menu PT-BR, Overlay suave, Humanizer

Cheat external para CS2: roda em processo separado, overlay por cima do jogo, menu completo em português e inglês. Liga, configura, joga. Sem injeção no jogo, sem alterar o executável do CS2 — fecha o cheat e o jogo continua de pé.

![Menu](assets/screenshots/menu.png)

![Gameplay](assets/screenshots/gameplay.png)

---

## O que vem na caixa

- `CS2ESP.exe` compilado e pronto pra rodar (nada de compilar)
- Menu desenhado por cima, com abas **Aim / Visuals / Extras / Mundo / Perfis / Config**
- Hotkeys configuráveis + tecla **PANIC (END)** que desliga tudo na hora
- Perfis salvos em `settings.ini` — sua config fica pronta pra próxima
- Idioma **PT-BR** e **EN** no menu
- DLLs de runtime inclusas (`libgcc_s_seh-1.dll`, `libstdc++-6.dll`)

## Aimbot (Mira)

- Alvo: **Head / Chest / Auto**
- FOV ajustável (5°–180°) + círculo de FOV na tela
- Range de 100 a 2000 unidades
- Smooth (suavidade) e Smooth Y separados
- **Humanizer**: deriva e passo variável — mira com mão, não com régua
- Reaction time (0–500 ms) pra não parecer robô
- Sticky target e **Predição** de movimento
- Gate de visibilidade (Off / tempo / EU)
- Ignorar NPCs
- **Mouse mode**: move o mouse relativo em vez de escrever ângulo

## ESP / Visuals

- **Box**: normal, cantos (corner) ou tracer, com outline e espessura ajustável
- **Health bar** com gradiente (verde → vermelho) e fade
- **Silhueta** do corpo opcional
- **Skeleton** com estilos Normal / Glow / Pulse / Tracer
- **Snapline** (linha) com posição e alvo (cabeça/pés) ajustáveis
- Nome, arma e distância
- Ícones de arma reais
- FOV circle
- Hit feedback na tela
- FPS do overlay ajustável (60 default)

## Extras

- Modo **Deathmatch**
- Cor de destaque: vermelho / ciano / verde / roxo / azul
- Salvar e aplicar config pelo menu
- Menu arrastável, posição, tamanho e opacidade ajustáveis

---

## Requisitos

- Windows 10/11 64-bit
- CS2 atualizado
- Rodar como **administrador** (para ler memória do processo)

## Como usar

1. Abra o CS2.
2. Execute `CS2ESP.exe` como administrador.
3. Ajuste no menu, salve o perfil e jogue.
4. **END** = panic (desliga tudo), **F11** = fecha o menu.

## Build do source

```bat
build.bat
```

Compila com `g++` (MinGW-w64). Saída em `CS2ESP.exe`.

---

> Venda e distribuição para uso onde cheats são permitidos ou para estudo. Use por sua conta e risco — ban é responsabilidade do usuário.
