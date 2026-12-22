# Inventário dos oito arquivos recebidos

Análise local dos arquivos enviados nesta conversa. A presença de um arquivo neste inventário não significa que ele já esteja integrado ao APK.

| Arquivo | Conteúdo verificado | Situação no repositório |
|---|---|---|
| `almighty-free-game-characters-v1.zip` | Orc Cook: 8.660 triângulos, 78 ossos, cinco clipes (idle, walk, run, attack, hurt). War Boar: 7.316 triângulos, 37 ossos, ciclo walk. | Recebido; ainda não copiado para o repositório. |
| `50Swords_fbx.zip` | 50 modelos FBX e mapas de cor, metálico e rugosidade. | Recebido; requer importação/conversão. |
| `ancient-ruins.glb` | 1 mesh, 1 material, aproximadamente 18.526 triângulos. | Recebido; ainda não copiado para o repositório. |
| `dr_doom_v2.glb` | 10 meshes, 176 nós, 1 skin, aproximadamente 115.886 triângulos; não contém clipes de animação. É o Doutor Destino, não Loki. | Recebido; não usado como substituto de Loki. Licença não confirmada no arquivo. |
| `elven-dagger.glb` | 1 mesh, aproximadamente 19.164 triângulos, textura diffuse, mapa ORM e normal embutidos. | **Copiado para** `app/src/main/assets/models/elven-dagger.glb`; renderização/equipamento ainda pendentes. |
| `Grass004_2K-JPG.zip` | Mapas JPEG 2K de cor, AO, displacement, normal e roughness. | Recebido; ainda não copiado para o repositório. |
| `castle-keep-v2-lod0.glb` | 8 meshes, 6 materiais, aproximadamente 31.902 triângulos. | Recebido; ainda não copiado para o repositório. |
| `grassy_cobblestone_4k.blend.zip` | Projeto Blender e mapas 4K de diffuse, normal EXR, roughness EXR, displacement e máscara. | Recebido; mapas EXR precisam de pipeline de conversão e redução para mobile. |

## Licenças

O arquivo `LICENSE.txt` do pacote Almighty declara CC0 1.0 para Orc Cook, War Boar, texturas e animações. Não encontrei um arquivo de licença dentro dos outros sete arquivos/pacotes enviados; portanto, o uso e a redistribuição desses recursos ainda precisam de confirmação da licença original antes de uma publicação pública.

## Personagem principal

Nenhum dos oito arquivos é o Loki. O arquivo `dr_doom_v2.glb` corresponde a Doutor Destino e não contém clipes de animação. O personagem jogável presente na etapa atual é um proxy geométrico temporário, usado apenas para validar controles, câmera e colisão. O modelo de Loki deve ser integrado separadamente quando estiver disponível no repositório.
