# Continuidade do fork pes2017-recomp

Atualizado em 2026-12-06. Leia antes de continuar alterações para este usuário.

## O que mudou em 2026-12-06

- `runtime/platform.cpp`: `primeMask` determinístico (1 núcleo grande); `perfMask` do guest fica com todos os núcleos (não regride os ~60 threads para 2 A75); novo `renderMask` = cluster pequeno em SoC de 2 big cores, usado pelo `RenderCore`. `PES17_PINNING=render` restaura o comportamento antigo (render no `perfMask`).
- `GameActivity.kt`: `Surface.setFrameRate()` (API 30+) em `surfaceChanged` e `onResume`; era o hint que faltava para o scheduler dar orçamento de 16 ms (hipótese para "minimizar e voltar melhora").
- **FPS na tela** novo: `PES17_DISPLAY_FPS` (0 = desligado). O swap passa a ser cronometrado por `PES17_FPS_LIMIT` (`frame_rate.h`), o guest não espera a janela (`renderer_resolve.cpp`), e o renderer decide por Bresenham quais quadros apresentar, pulando os draws dos demais (`renderer_frame.cpp`). Não combina com `PES17_FRAMEGEN` (o framegen vence e o display fps é ignorado). UI: Settings > Taxa de quadros > "FPS na tela".
- **Áudio mudo de verdade**: `PES17_NO_AUDIO=2` (o app manda 2 quando Som está desligado). O XMA continua recebendo pacotes e atualizando offsets/loops, mas não chama FFmpeg: produz silêncio (`runtime/apu/xma.cpp`). `=1` mantém o comportamento antigo (só sem saída).
- **Aniso**: `PES17_MAX_ANISO` agora tem slider (Automático/1/2/4/8/16) em Settings.
- **Small passes**: `PES17_SMALL_PASSES` exposto como switch (recorta a torcida; usar com crowd off).
- **Escala de cena** ganhou 33% e 40% (Settings e Quick Graphics); `Prefs.sceneScalePercent` aceita 30..100.
- Strings en/pt-BR adicionadas; `docs/switches.md` atualizado.

Ainda não medido no aparelho. Próximo passo: build, testar FPS na tela (30/24 e 60/24), comparar com off, e medir `PES17_GPU_TIMING`/`PES17_STUTTERS`.

## Objetivo e aparelho-alvo

Fork pessoal Android do recomp PES 2017. O usuário joga apenas neste fork e usa um Helio G85, 8 GB de RAM, Mali-G52 MC2, Vulkan 1.1. Relata FPS médio perto de 30, mas lentidão oscilante e latência de quadro na faixa de 40 ms. Ao minimizar e voltar, CPU passa a trabalhar melhor e o jogo fica mais jogável; sem isso o uso visto é perto de 20%. A temperatura percebida passa de 30 graus (não há ainda captura padronizada de temperatura ou clocks). O fork tem também uma implementação local de D-pad solicitada anteriormente.

A tarefa mais recente: revisar relatos de desempenho do upstream, aplicar correções claras, adicionar qualidade de cena 50%/75%, discutir proporção 4:3 e investigar “pulo de quadros” estilo PPSSPP. O usuário pediu deixar documentação de continuidade para outro agente.

## Remotes e estado Git

- `origin`: `Doctor45dev/pes2017-recomp` (fork do usuário).
- `upstream`: `dzakyraf/pes2017-recomp` (projeto original).
- Branch `fix/cpu-affinity-helio-g85`, HEAD `174e4d7` (“split prime and perf core masks for two-big-core SoCs”).
- A working tree está suja com alterações locais do usuário e alterações desta conversa. **Não descarte, resete, restaure ou reformate o conjunto de diffs.** Não houve commit.
- `docs/AI_HANDOFF.md` é este handoff, criado a pedido do usuário.

## O que o usuário relatou e questões do projeto original

Issues upstream relevantes vistas nesta revisão:

- #50: POCO C65/Helio G85, Mali-G52 MC2, 8 GB. Foco em detectar núcleos grandes por `cpu_capacity`, porque frequência classifica os Cortex-A55 como rápidos; limiares de RAM de aparelhos de 8 GB; perfil Low removendo sombra de forma contraproducente; Quick Graphics não carregava adaptação de carga. https://github.com/dzakyraf/pes2017-recomp/issues/50
- #45: G85 limitado a 30 FPS, jogo em câmera lenta/baixo FPS. https://github.com/dzakyraf/pes2017-recomp/issues/45
- #25: desempenho G85 17–24 FPS, pede redução de resolução. https://github.com/dzakyraf/pes2017-recomp/issues/25
- #52: slow motion/áudio lento num Dimensity 7300 mesmo sem FPS cair, pode envolver pacing/taxa de simulação. https://github.com/dzakyraf/pes2017-recomp/issues/52
- #60: slowdown em Mali-G76 sem muitos dados. https://github.com/dzakyraf/pes2017-recomp/issues/60

Mais contexto na discussão anterior do chat. Não afirmar que os ajustes melhoraram o aparelho: não rodamos jogo nem fizemos captura A/B.

## Alterações de desempenho feitas nesta conversa

Arquivos relevantes (mas seus diffs também misturam mudanças anteriores):

- `runtime/android/perf.cpp`: `FindCores()` agora prefere `/sys/devices/system/cpu/cpuN/cpu_capacity`, limiar 90% do máximo; fallback continua por frequência. Prewarm usa 7500 MB + ao menos 2 núcleos rápidos para 40 pipelines/600 ms; patamar médio 5500 MB. Upload arena 384 MB a partir de 7500 MB, 256 MB a partir de 5500 MB. Cache de texturas 1536 MB a partir de 11000 MB. Mantida a proteção `PES17_NO_SHADOW` só em RAM <=6000 MB.
- `DeviceProfile.kt`: Low deixou de ativar `lowMemory` e passou a `loadScale=true`.
- `QuickGraphics.kt`: painel agora inclui chave de adaptação por carga, preserva o valor ao reaplicar o preset/reiniciar.
- `runtime/android/jni.cpp`: CPU ms/frame usa delta de CPU de processo dividido por quadros apresentados; GPU fence wait usa delta dos contadores divididos pelos quadros do intervalo e tolera reset periódico. Conferir revisão: os contadores resetam em blocos de 600 swaps em `runtime/gpu/vulkan/renderer_resolve.cpp`; a lógica de delta lida com reset observado, mas carga concorrente pode gerar pequena imprecisão.
- HUD: 40 ms de tempo de quadro corresponde aproximadamente a 25 FPS (1000/FPS), não é prova de 40 ms de GPU.

## Escala da cena e resoluções

- `SettingsActivity.kt` e `QuickGraphics.kt`: slider de cena tornou-se discreto: 50, 75, 80, 85, 90, 95, 100%. FSR/escala 1x e limites de escala dinâmica no runtime existentes.
- “Display resolution” (`resolutionScale`) não reduz carga de renderização nesse port. `PES17_SCENE_SCALE` é o ajuste relevante: as superfícies internas podem chegar a 50% (640x360 nominal), depois são apresentadas maiores.
- 4:3 **não foi implementado**. Runtime em `runtime/main.cpp::Widen` e `runtime/gpu/vulkan/presenter.cpp::Letterbox` só interpreta proporção customizada acima de 16:9; a câmera original é 16:9. Para 4:3 bem feito seria preciso entender e recalibrar projeção/câmera do jogo e também HUD/UI; apenas mudar letterbox cria barras/corte e não dá o enquadramento desejado. Texto de ajuda em strings foi mudado para explicar a limitação. Não adicione uma opção enganosa de 4:3 sem fazer esse trabalho e validar em jogo.

## Pulo de quadros tipo PPSSPP: conclusão inicial

O projeto já tem `PES17_FPS_LIMIT` e **frame generation** (`PES17_FRAMEGEN`), que são coisas diferentes de frameskip. `docs/frame-generation.md` documenta a interpolação do presenter (30 quadros reais + quadros estimados para display de 60 Hz). A prioridade do usuário para áudio é específica: preservar o timing dos sons de toque na bola e de chute. Os demais sons são de baixa prioridade; ao validar qualquer protótipo, verificar principalmente se esses efeitos continuam no momento certo.

A simulação do jogo e a apresentação não são loops independentes simples. A engine recompilada emite desenhos e sincroniza troca via `VdSwap`; `runtime/frame_rate.h::PaceSwap()` espera antes de `gpu::Swap()`, e a thread vblank entrega relógio e sincronização em `runtime/gpu/gpu.cpp`/kernel. `runtime/gpu/vulkan/renderer_frame.cpp::FinishFrame()` submete cada frame produzido pelo título, identifica frames com mundo (`worldDrawn`), atualiza scaler/contadores e entrega imagem ao presenter. O presenter pode substituir frames velhos no modo sem blank, mas isso não pula trabalho de renderização.

Duas variantes possíveis, ambas ainda não implementadas:

1. **Render skip com simulação mantida:** manter o título/CPU, selecionar quadros do mundo que realmente executam passes caros, reutilizar a última imagem nos quadros intermediários. Risco: renderização e comando GPU fazem parte da sincronização D3D; ignorar draws sem preservar efeitos, queries, resolves e feedback pode quebrar lógica do jogo. Pode reduzir GPU, mas tende a duplicar imagem/stutter, e não resolve limite CPU.
2. **Pular atualização do jogo e renderizar em taxa menor:** perigoso. Pode desacelerar gameplay, áudio XMA, temporizadores e vblank; o issue #52 demonstra que limitar/pacing pode se manifestar como câmera lenta sem FPS visivelmente baixo. Não mexer em `VdSwap`, relógio ou vblank para fazer “frameskip”.

Recomendação: antes de codificar, capturar log/performance do jogo no G85 com `PES17_STUTTERS=1`, `PES17_GPU_TIMING=1` e HUD corrigido, numa mesma cena. Se GPU for o limitador, prototipar **somente render skip** por trás de chave experimental, nos draws de mundo plenamente identificados, mantendo interfaces e fluxo de sincronização. Comparar GPU ms, CPU ms, FPS/pacing, som de toque e chute e avanço da partida; outros sons são baixa prioridade para este usuário. Desligar automaticamente se a cadência do presenter/engine sair do esperado. Frameskip tradicional tende a piorar a fluidez visual; primeiro experimente 50% de cena, load-scale e cap 30/45 como controles conhecidos.

## D-pad

A implementação já modificada está em `ControlLayout.kt`, `TouchOverlayView.kt`, `ControlEditPanel.kt`, `edit_panel.xml`, `strings.xml`, junto a outras edições. Novos layouts preferem D-pad e permitem alternar para analógico; layouts persistidos antigos sem elemento D-pad preservam o analógico. Ainda não foi buildada nem testada no aparelho nesta sessão. Preservar.

## Alterações pré-existentes que aparecem nos diffs

Antes desta rodada já havia alterações não commitadas de afinidade CPU em `runtime/platform.cpp`, medição/HUD em `runtime/android/jni.cpp`, cache de pipeline/textura em `runtime/gpu/vulkan/{pipeline.cpp,pipeline.h,texture_cache.cpp}`, ajustes em UI e prefs, modos de desempenho sustentado e afinidade. Elas não são todas novas desta rodada. A sessão acrescentou mais edições nos mesmos arquivos e D-pad também já era um trabalho autorizado anterior. Inspecione `git diff` por arquivo antes de editar.

## Verificação executada e pendências

- `git diff --check`: passou.
- Parse XML de `strings.xml` e `activity_settings.xml`: passou.
- Tentativa local `sh gradlew :app:compileDebugKotlin --offline` foi interrompida quando o wrapper tentou baixar Gradle 8.11.1. O usuário esclareceu que compila pelo GitHub Actions, não pelo celular; priorizar o build do GitHub e não repetir download/build local sem necessidade. Nenhum APK foi instalado/aberto e nenhum jogo foi medido.
- Repetir compile/build só quando a distribuição Gradle e Android SDK/NDK estiverem disponíveis, sem instalar app automaticamente.
- Próxima etapa: revisar todo o diff combinado, compilar, corrigir erros reais, verificar se `QuickGraphics` para de descartar `loadScale` e rodar avaliação A/B no aparelho quando usuário puder. Perguntar antes de gastar cota/baixar instalação; para editar no repositório o usuário já disse “pois faça” e “ver se dá para tentar corrigir logo”, então as alterações locais de continuação estão autorizadas, mas não presumir autorização para publicar ou instalar APK.

## Auditoria de 2026-11-30 (hub de IAs)

Revisão do diff combinado feita com `agy` (Kotlin/UI), `codex` (runtime C++) e checagem local. Nenhum worker alterou arquivos. Correções aplicadas nesta rodada:

- `GameActivity.kt`: `statsValues` passou de `FloatArray(9)` para `FloatArray(11)`. Antes o HUD mostrava `CPU/frame: 0.0 ms · GPU wait: 0.0 ms` sempre, porque `nativeStats` só escreve os índices 9 e 10 com `len >= 10/11`.
- `TouchOverlayView.kt::drawDpad`: setas cima/baixo estavam invertidas (o guest usa Y para cima, e `moveDpad` já negava o delta). Agora `direction[1] > 0` acende o triângulo de cima.
- `DeviceProfile.kt` (Tier.LOW) usa 60% e o slider virou passos discretos; 60 foi devolvido à lista em `QuickGraphics.kt` e `SettingsActivity.kt` (`50,60,75,80,85,90,95,100`). Sem isso, `indexOf` dava -1 e a UI mostrava 75% com 60 salvo.
- `ControlEditPanel.kt`: "Reset this" preserva o modo de movimento (stick/D-pad) em vez de deixar os dois ocultos ou os dois visíveis; a troca pelo botão "Use D-pad" agora chama `keepApart`.
- Comentário de `DeviceProfile.kt` e texto de `scene_scale_hint` atualizados (o load-scale está no preset Low; 60% também é passo válido).

Medições reais neste G85 (não suposição), lidas do próprio aparelho:

- `MemTotal` = 7.931.664 kB ≈ 7745 MB → os limiares de 7500 MB valem aqui: arena 384 MB e prewarm 40 pipelines/600 ms. Não baixar sem medir outro aparelho.
- `cpu_capacity`: 6×A55 = 516, 2×A75 = 1024. O limiar de 90% (921) deixa só os 2 A75 como "fast"; `FindCores` está correto para este SoC.
- Frequências: A55 1.8 GHz, A75 2.0 GHz; com 91% (1820 MHz) o bloco "wide" de `platform.cpp` é ativado (bigMask = 2), mas `primeMask` continua com os DOIS A75 (o comentário diz "first big only" e está errado).

Ponto em aberto (decisão, não bug): `Prefs.pinningMode` tem default "wide" e `applyOptions` sempre seta `PES17_PINNING`, então o comportamento vale para qualquer aparelho, não só 2-big-core. E o bloco auto-wide joga `workerMask` inteiro em `perfMask`; como `RenderCore` em Mali usa `perfMask`, o pinning de render por cluster vira no-op no G85. Avaliar antes de mexer: separar a máscara de render da máscara de guest.

Pulo de quadros: a documentação em `docs/performance.md` foi conferida contra o código e está correta (`PaceSwap` chamado em `runtime/kernel/video.cpp:150`, relógio avançado em `VBlankWorker`, `FinishFrame`/`worldDrawn` em `renderer_frame.cpp`, descarte de frames antigos só fora da cadência de console, `framegen` pareia dois frames reais via `history[p ^ 1]`). Ajuste feito: `PES17_STUTTERS` só vale na cadência de 60 — sob `PES17_FPS_LIMIT` ele se desliga sozinho.

Render-skip: opção experimental `PES17_RENDER_SKIP=N`, ligada pelo switch "Skip frames to lighten the GPU" em Configurações (grava `N=2`, efeito após reiniciar). Build `6879b8d` testada no aparelho: o frameskip **melhora o desempenho**, mas com ele ligado **alguns jogadores apareciam pretos**, porque a primeira versão descartava todo draw de cor/profundidade do quadro pulado, inclusive os que geram texturas em superfícies próprias (kits/rostos) — textura gerada num quadro pulado ficava preta. Correção (nesta rodada, não compilada ainda): o `Draw` só descarta os draws na superfície de cor de onde o quadro apresentado foi resolvido, aprendida em `renderer_resolve.cpp::Swap` (`g.worldColourKey`); demais superfícies continuam desenhando. `PES17_RENDER_SKIP_ALL=1` restaura o corte antigo (A/B). `FinishFrame` repete a última imagem completa usando o mecanismo de posse do black-frame guard; desliga sozinho com `PES17_FRAMEGEN`.

Tradução: a tela de Configurações e o diálogo "Gráficos e desempenho" estão em pt-BR em `android/app/src/main/res/values-pt/strings.xml` (o resto do app segue em inglês, com fallback no `values/strings.xml`). Nomes técnicos ficam em inglês (Wide/Big/Shared/Off, MSAA, FSR, FPS, GPU, `PES17_*`). `QuickGraphics` montava os botões de predefinição a partir do nome do enum; agora usa `preset_low/medium/high`.

Pendente: compilar (GitHub Actions) e testar no aparelho a correção dos jogadores pretos e conferir a tradução no aparelho.
