# Roteiro de desenvolvimento

## Etapa 1 — Fundação Android e primeira jogabilidade
- [x] Estrutura Android, Activity em paisagem e renderização OpenGL ES 3.
- [x] Cena 3D de pátio, pilares, muros, templo e portal.
- [x] Joystick, câmera em terceira pessoa, movimento e colisão básica.
- [x] Corrida, pulo, agachamento e escalada em paredes marcadas.
- [x] Sequência visual básica de socos.
- [x] Painel de inventário com botão para equipar/desequipar adaga.
- [x] Adaga GLB adicionada aos assets e caminho de carregamento/renderização implementado.

## Etapa 2 — Importação 3D e personagem
- [x] Parser glTF 2.0/GLB no motor C++ (cgltf).
- [x] Leitura de geometria, índices, normais, UVs e imagem base-color embutida da adaga.
- [x] Código de equipamento da adaga conectado à interface e ao motor.
- [ ] Validar visualmente adaga e equipamento em aparelho Android físico.
- [ ] Materiais PBR completos (base color, metallic-roughness e normal map).
- [ ] Modelo correto de Loki com esqueleto e animações.
- [ ] Skinning esquelético e máquina de estados de animação.
- [ ] Animações de idle, caminhada, corrida, pulo, queda, aterrissagem, socos, chutes, esquiva, agachamento e escalada.
- [ ] Integrar outras armas, castelo, ruínas e materiais de chão recebidos.

## Etapa 3 — Combate e inimigos
- [ ] Hitboxes, dano, vida, reação a impactos e estados de combate.
- [ ] Inimigos com IA, percepção, perseguição, ataque e retorno.
- [ ] Integrar personagens auxiliares com licença confirmada.
- [ ] Chefes, checkpoints e arenas.
- [ ] Magias, ilusões, clones, teleporte e progressão de habilidades.

## Etapa 4 — Jogo completo
- [ ] Missões com objetivos e sequência narrativa.
- [ ] Inventário com coleta, categorias, atributos e troca de equipamentos.
- [ ] Salvamento/carregamento, áudio, efeitos visuais e interface final.
- [ ] Otimização de memória, carregamento e desempenho.
- [ ] Testes em Android físico e correção de regressões.

## Critério de conclusão
Uma etapa só é considerada concluída depois de compilar sem erros, passar pelos testes disponíveis e ter suas limitações registradas. Um APK compilado não substitui o teste no aparelho.
