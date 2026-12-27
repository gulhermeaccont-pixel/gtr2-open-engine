# Open-GTR2 no Android (ramo android-port)

## Estado (2026-12-27)
- APK compila no GitHub Actions (`.github/workflows/android.yml`); o relatório de cada build fica em `ci-report.txt`.
- O APK é um visualizador: abre um `.dds` ou `.mas` do GTR2 do próprio jogador e mostra as texturas. Não testado em aparelho.
- `game/`: 300 de 303 arquivos compilam com o NDK (faltam `bink.c`, sem FFmpeg, e `theme*.c`, sem Lua).
- Renderizador Vulkan: DXT é descompactado para RGBA8 em GPU sem BC (não testado em jogo).

## Falta para o jogo rodar
1. Camada de plataforma (`game/plat.h`): cerca de 112 funções `plat_*` sem implementação no Android.
2. Renderizador (`game/gfx.h`, cerca de 154 funções `gfx_*`): portar `platforms/pc/src/vulkan`, que hoje inclui `windows.h`.
3. Lua (temas/menus) e, para os vídeos, FFmpeg.
4. Controles de toque/giroscópio, áudio e acesso à pasta do jogo.

Ordem sugerida: arquivos, tempo, memória e threads; depois renderizador; depois menus; depois pista.
