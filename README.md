# LOKI: GOD OF DECEPTION

Projeto Android nativo de ação 3D, câmera em terceira pessoa e estrutura baseada em missões.

## Fundação atual
- Activity Android em paisagem e tela imersiva.
- `GLSurfaceView` com OpenGL ES 3.0.
- Renderizador C++ via JNI/Android NDK.
- Cena procedural de teste com piso, cubo e núcleo mágico luminoso.
- Câmera orbital de diagnóstico controlada por arrasto.
- GitHub Actions para compilar APK debug e publicar artefato.

Esta etapa não contém o personagem Loki, animações, combate, IA ou missões jogáveis. A geometria atual valida apenas o pipeline gráfico.

## Compilação
JDK 17, Android SDK Platform 35+, NDK 28.2.13676358, CMake 3.22.1 e Gradle 8.13. Execute `gradle assembleDebug`.

APK: `app/build/outputs/apk/debug/app-debug.apk`.

## Próxima etapa
Importador glTF/GLB, personagem com esqueleto/animações, câmera de terceira pessoa e controle por toque.

Projeto de fã não oficial. Personagens e elementos Marvel pertencem aos respectivos titulares.