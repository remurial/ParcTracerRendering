# ParticleRender DLL + Unity

- `ParcTracerUnity.cpp` — C-обёртка над `src/particle_renderer.cpp` (экспортирует `ParcTracer_GetVersion` и `ParcTracer_RenderParticles`).
- `ParcTracerNative.cs` — C# P/Invoke обёртка.
- `ParcTracerParticleRenderer.cs` — рендер частиц Unity через DLL.
- `ParticleEffectsController.cs` — 4 эффекта (огонь, дым, дождь, снег) + запуск/остановка.

## Как собрать DLL (VS 2022)
1. Создать DLL-проект C++ (x64).
2. Добавить `src/particle_renderer.cpp` и `ParcTracerUnity.cpp`.
3. Включить путь `include/`, стандарт C++17, отключить предкомпилированные заголовки.
4. Собрать `Release | x64`.

## Как запустить в Unity
1. `ParcTracerRenderingDLL.dll` (x64) положить в `Assets/Plugins/x64/`.
2. Скрипты `*.cs` положить в `Assets/Scripts/`.
3. На пустой объект повесить `ParticleEffectsController`, нажать Play.
4. Управление: кнопки на экране, Space — все, 1–4 — по отдельности.