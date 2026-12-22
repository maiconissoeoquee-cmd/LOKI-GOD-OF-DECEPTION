# LOKI: GOD OF DECEPTION

Jogo de ação 3D para Android, desenvolvido com Java, C++17, JNI e OpenGL ES 3.0. A arquitetura atual é nativa e organizada para evoluir por missões.

## Estado atual
- Activity Android em modo paisagem e renderização OpenGL ES 3.
- Cena de pátio/templo construída no motor C++.
- Câmera em terceira pessoa, joystick, soco em sequência, pulo, corrida, agachamento, escalada em superfícies marcadas e inventário.
- Colisão básica do jogador com limites do cenário, pilares e paredes.
- Importador nativo GLB/glTF com cgltf 1.15 e decodificação de imagem base-color embutida com stb_image.
- A adaga élfica foi adicionada em `app/src/main/assets/models/elven-dagger.glb`; existe código para carregá-la, desenhá-la no altar e alternar seu equipamento pela interface, posicionando a malha na mão do personagem.
- GitHub Actions compila o APK debug e publica o artefato. O build da etapa de equipamento foi concluído com sucesso.

## Limitações desta etapa
A figura do jogador continua sendo um proxy geométrico temporário, não o modelo final de Loki. Nenhum dos oito arquivos recebidos é Loki: `dr_doom_v2.glb` é Doutor Destino e não deve ser usado como substituto.

A adaga usa atualmente malha, índices, normais, UVs e textura base-color. Os mapas ORM e normal do arquivo ainda não alimentam um material PBR completo. Os outros sete recursos foram inspecionados, mas ainda não foram copiados para o repositório/APK: ruínas, castelo, personagens auxiliares, pacote de espadas e materiais de chão aguardam integração/conversão. As licenças dos demais recursos precisam ser confirmadas antes da redistribuição.

O combate atual contém apenas uma sequência visual de socos e animação de arma. Ainda não há inimigos com IA, vida/dano, hitboxes ou combate completo. Também faltam esqueleto e animações importadas, chutes, esquivas, missões, salvamento, magia e testes visuais/funcionais em aparelho físico. A escalada está limitada às superfícies identificadas no pátio.

## Compilação
Use JDK 17, Android SDK Platform 35, NDK 28.2.13676358, CMake 3.22.1 e Gradle 8.13.

```bash
gradle assembleDebug
```

O APK debug é gerado em `app/build/outputs/apk/debug/app-debug.apk`. Build aprovado não significa que o jogo já foi validado em aparelho físico.

Consulte [docs/ASSET_INVENTORY.md](docs/ASSET_INVENTORY.md) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Projeto de fã não oficial. Personagens e elementos Marvel pertencem aos respectivos titulares.
