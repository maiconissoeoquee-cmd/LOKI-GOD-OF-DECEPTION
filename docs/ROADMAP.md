# Roteiro de desenvolvimento

## Etapa 1 — Fundação Android e primeira jogabilidade
- [x] Repositório e estrutura Gradle/Android.
- [x] Activity em paisagem e superfície OpenGL ES 3.0.
- [x] Renderizador C++ carregado por JNI.
- [x] Build debug Android pelo GitHub Actions.
- [x] Cena 3D de pátio com chão, pilares, muros, templo e portal.
- [x] Joystick e câmera em terceira pessoa.
- [x] Movimento, corrida, colisão básica, pulo, agachamento e escalada em paredes marcadas.
- [x] Sequência visual básica de socos.
- [x] Painel inicial de inventário.
- [x] Modelo GLB de adaga copiado para os assets Android.

## Etapa 2 — Importação 3D e personagem
- [ ] Importador glTF 2.0/GLB no motor C++.
- [ ] Carregamento de geometria, índices, normais, UVs, materiais e texturas PBR.
- [ ] Modelo correto de Loki com esqueleto e animações.
- [ ] Skinning esquelético e máquina de estados de animação.
- [ ] Animações de idle, caminhada, corrida, pulo, queda, aterrissagem, socos, chutes, esquiva, agachamento e escalada.
- [ ] Equipar e exibir armas no personagem.
- [ ] Integração de castelo, ruínas e materiais de chão.

## Etapa 3 — Combate e inimigos
- [ ] Hitboxes, dano, vida, reação a impactos e estados de combate.
- [ ] Inimigos com IA, percepção, perseguição, ataque e retorno.
- [ ] Integrar os personagens auxiliares com licença confirmada.
- [ ] Chefes, checkpoints e arenas.
- [ ] Magias, ilusões, clones, teleporte e progressão de habilidades.

## Etapa 4 — Jogo completo
- [ ] Missões com objetivos e sequência narrativa.
- [ ] Inventário funcional, coleta e troca de equipamentos.
- [ ] Salvamento e carregamento de progresso.
- [ ] Áudio, efeitos visuais e interface final.
- [ ] Otimização de memória, carregamento e desempenho.
- [ ] Testes em aparelhos Android físicos e correção de regressões.

## Critério de conclusão

Uma etapa só é considerada concluída depois de compilar sem erros, passar pelos testes disponíveis e ter suas limitações registradas. Um APK compilado não substitui o teste de execução no aparelho.
