# LOKI: GOD OF DECEPTION

Jogo de ação 3D para Android, desenvolvido com Java, C++17, JNI e OpenGL ES 3.0. A arquitetura atual é nativa e organizada para evoluir por missões.

## Estado atual

- Activity Android em modo paisagem e renderização OpenGL ES 3.
- Cena de pátio/templo construída no motor C++.
- Câmera em terceira pessoa que acompanha o jogador e aceita controle por arrasto.
- Controles táteis: joystick, soco em sequência, pulo, corrida, agachamento, escalada em superfícies marcadas e inventário.
- Colisão básica do jogador com limites do cenário, pilares e paredes.
- Um modelo GLB de adaga está incluído em `app/src/main/assets/models/elven-dagger.glb`.
- GitHub Actions compila o APK debug e publica o artefato do build.

## Limitações explícitas desta etapa

A figura exibida no jogo é somente um proxy geométrico temporário para validar movimento, câmera e combate. Ela não é o modelo final de Loki. Oito arquivos de recursos foram recebidos, mas o único modelo binário que já está dentro do repositório é a adaga élfica. O modelo de Loki não está entre esses oito arquivos.

Os socos têm animação visual de sequência, mas ainda não há inimigos com vida/dano, combate completo, esqueleto importado, animações de arquivo, magia, missões ou salvamento. A escalada está limitada às superfícies identificadas no pátio. A importação de GLB e o uso de texturas PBR ainda são etapas seguintes.

## Compilação

Use JDK 17, Android SDK Platform 35, NDK 28.2.13676358, CMake 3.22.1 e Gradle 8.13.

```bash
gradle assembleDebug
```

O APK debug é gerado em `app/build/outputs/apk/debug/app-debug.apk`. O workflow também publica o arquivo como artefato da execução.

## Recursos

Consulte [docs/ASSET_INVENTORY.md](docs/ASSET_INVENTORY.md) para a verificação técnica dos oito arquivos recebidos e das licenças encontradas.

Projeto de fã não oficial. Personagens e elementos Marvel pertencem aos respectivos titulares.
