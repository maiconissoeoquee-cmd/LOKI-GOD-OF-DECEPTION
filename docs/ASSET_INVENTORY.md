# Inventário dos oito arquivos recebidos

A presença de um arquivo nesta lista não significa que ele já esteja integrado ao APK.

| Arquivo | Conteúdo verificado | Situação |
|---|---|---|
| `almighty-free-game-characters-v1.zip` | Orc Cook: 8.660 triângulos, 78 ossos e clipes idle/walk/run/attack/hurt. War Boar: 7.316 triângulos, 37 ossos e ciclo walk. | Recebido e inspecionado; ainda não copiado ao repositório. |
| `50Swords_fbx.zip` | 50 modelos FBX e mapas de cor, metálico e rugosidade. | Recebido; requer importação/conversão. |
| `ancient-ruins.glb` | 1 mesh, 1 material, aproximadamente 18.526 triângulos. | Recebido; ainda não copiado ao repositório. |
| `dr_doom_v2.glb` | 10 meshes, 176 nós, 1 skin, aproximadamente 115.886 triângulos; sem clipes. É Doutor Destino, não Loki. | Não será usado como substituto de Loki; licença não confirmada. |
| `elven-dagger.glb` | 1 mesh, aproximadamente 19.164 triângulos, textura diffuse, ORM e normal embutidos. | **Integrado parcialmente:** código lê malha, índices, normais, UVs e base-color; inclui desenho no altar e alternância de equipamento na mão. ORM/normal não estão no shader. Renderização ainda requer validação visual em aparelho. |
| `Grass004_2K-JPG.zip` | Mapas JPEG 2K de cor, AO, displacement, normal e roughness. | Recebido; ainda não copiado ao repositório. |
| `castle-keep-v2-lod0.glb` | 8 meshes, 6 materiais, aproximadamente 31.902 triângulos. | Recebido; ainda não copiado ao repositório. |
| `grassy_cobblestone_4k.blend.zip` | Projeto Blender e mapas 4K diffuse, normal EXR, roughness EXR, displacement e máscara. | Recebido; requer conversão e otimização para mobile. |

## Licenças
O `LICENSE.txt` do pacote Almighty declara CC0 1.0 para Orc Cook, War Boar, texturas e animações. Não foi identificado arquivo de licença nos outros sete arquivos/pacotes; o uso e a redistribuição precisam de confirmação da licença original.

## Loki
Nenhum dos oito arquivos é Loki. `dr_doom_v2.glb` corresponde a Doutor Destino e não contém clipes de animação. O personagem jogável continua sendo um proxy geométrico temporário. O modelo correto de Loki deve ser integrado separadamente.
