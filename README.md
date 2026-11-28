# Archetype v2.2 (Native C++ / DirectX 11)

**Archetype** (antes *Folder Manager*) es una aplicación nativa y de código abierto para Windows escrita en **C++20** y acelerada por **DirectX 11** + **Dear ImGui**, diseñada para crear, organizar y gestionar proyectos basados en carpetas con latencia mínima.

Hecho con amor por **[iXyren](https://github.com/ixyren)**.

---

## ✨ Novedades de Archetype v2.2

- **Revelado Circular DX11 al Cambiar de Tema:** Shader HLSL personalizado que expande el nuevo tema en un círculo suave con halo luminoso desde el punto exacto del clic.
- **6 Temas de Color Dinámicos:** **Océano Azul**, **Amatista**, **Esmeralda**, **Atardecer**, **Rosa Neón** y **Monocromo** configurables desde Ajustes.
- **Barra de Título Personalizada Opcional:** Activable en Ajustes, integrada con el tema activo, bordes redondeados Windows 11, arrastre nativo y botones animados de ventana.
- **Instalador Oscuro Material You 3:** Instalador renovado con la identidad visual exacta de Archetype (modo Normal con desinstalador y modo Portable).
- **Rutas Relativas Inteligentes para Resultados:** Los archivos de resultado vinculados se guardan de forma relativa a la carpeta del proyecto (con migración automática si mueves o renombras carpetas padre).
- **Ejecutable 100% Autónomo:** Enlazado estáticamente (`-static`) sin dependencias de DLLs externas del compilador.

---

## 🚀 Arquitectura y Rendimiento

- **Cero Bloat:** Consumo inferior a **~15 MB de RAM** y arranque casi instantáneo.
- **Gestión Nativa de Archivos Ocultos (Win32):** Lectura/escritura directa con `GetFileAttributesW` y `SetFileAttributesW` con soporte Unicode completo para `.fm_config.json`.
- **Compatibilidad Total con Proyectos Existentes:**
  - Patrón de detección: `^(\d{5})_(.+)$` (ej. `00001_MiProyecto`).
  - Configuración oculta `.fm_config.json` por proyecto con preservación de `createdAt` y `resultFilePath`.
- **Vistas Cuadrícula y Lista**, búsqueda instantánea, filtros por estado (*Pendiente*, *Completo*, *Fallido*, *Documento*), generador con vista previa en vivo y editor jerárquico de presets (con importar/exportar JSON).

---

## 🛠️ Cómo Compilar

1. Ejecuta el script de compilación (requiere LLVM-MinGW `clang++` y `llvm-windres`):
   ```cmd
   build.bat
   ```
   Esto genera `Archetype.exe` en la raíz del proyecto.
2. Para generar el instalador de Windows (modo Normal + modo Portable con Inno Setup 6):
   ```cmd
   iscc installer.iss
   ```
   Genera `build\Archetype_v2.2_Installer.exe`.
