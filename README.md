# BSDodge — mod de Brawl Stars para iOS, desde 0

Esqueleto **compilable** de una dylib arm64/arm64e que inyecta:
- menú flotante UIKit (botón "BS" arrastrable + panel con switches/sliders, guarda en NSUserDefaults)
- loop de 30 Hz en el hilo principal
- resolver IL2CPP **por nombre** (`il2cpp_class_from_name` / `il2cpp_class_get_field_from_name` → no hay offsets numéricos que se rompan)
- **autododge** (16 direcciones, lookahead, ping comp, suavizado) y **auto-aim predictivo**
- xray/killaura: marcados TODO (los tenés que enganchar a tu dump)

## Estructura

~~~text
bsdodge/
├── Makefile                    # build Theos
├── BSDodge.plist               # filtro por bundle id (com.supercell.laser)
├── control
├── src/
│   ├── Offsets.hpp             # ◀ ÚNICO archivo a editar con tu dump.cs
│   ├── IL2CPP.hpp              # resolver il2cpp_* (dlsym) + helpers read/write
│   ├── Dodge.hpp               # lógica pura: solve() y predictAim() (testeable en PC)
│   ├── Settings.h              # Config + NSUserDefaults
│   ├── Menu.h / Menu.mm        # UI flotante
│   └── Tweak.mm                # constructor, loop 30 Hz, lectura/escritura del juego
├── scripts/wsl_setup.sh        # instala Theos en WSL2 Ubuntu
├── scripts/patch_ipa.sh        # IPA + BSDodge.dylib -> IPA parcheado (alternativa a TrollFools)
├── scripts/inject_dylib.py     # inyector Mach-O en Python puro (thin/fat arm64)
└── .github/workflows/build.yml # build en la nube (macOS runner) → artifact dylib
~~~

## Dónde escribís el código (Windows)

**Opción A — local, recomendada: VS Code + WSL2.**
1. PowerShell (admin): `wsl --install -d Ubuntu` → reiniciar → crear usuario.
2. Abrir Ubuntu y correr: `bash /mnt/c/.../bsdodge/scripts/wsl_setup.sh` (o copiá la carpeta a `~/bsdodge` y corré `bash scripts/wsl_setup.sh`).
3. En Windows: instalá **VS Code** + extensión **WSL**; desde Ubuntu: `cd ~/bsdodge && code .`
4. Editar `src/Offsets.hpp` con los nombres de tu dump.cs (Il2CppDumper).
5. Compilar: `make` → la dylib queda en `.theos/obj/` (`find .theos -name BSDodge.dylib`).

**Opción B — sin instalar nada: GitHub Actions.**
Subí la carpeta a un repo → pestaña Actions → workflow **build-dylib** → descargá el artifact `BSDodge-dylib`. El workflow instala Theos y `make` en un runner macOS.

## Dónde va la dylib

| Dispositivo | Cómo |
|---|---|
| iPhone con **TrollStore** (iOS 14.0–17.0, 26.6.1 y 27.x con TrollStore27) | Instalá **TrollFools** → abrí la app → elegí Brawl Stars → *Inject* → seleccioná `BSDodge.dylib`. En iOS 27 ver la sección de abajo |
| iPhone sin TrollStore | Extraer IPA desencriptada → `insert_dylib` (o azulejo/Sideloadly *Tweak Injection*) → firmar con **Sideloadly** en Windows |
| Con jailbreak (Dopamine/ElleKit) | `make package` → instalá el .deb con Filza/Sileo |

## Tu caso: iOS 27

TrollStore volvió con el fork **TrollStore27** (`github.com/embabyty/TrollStore27`, rama `ios27`): soporta **iOS 27.0 RC – 27.x (builds 24A–24Z)** y 26.6.1 (23G82). Mirrors con Releases: `github.com/youssryeldmasy59-ops/TrollStore27`, `github.com/klogaraa/TrollStore27`.

1. **AltStore o SideStore** en el iPhone (AltServer en Windows). Solo hace falta para el primer sideload.
2. Bajá **`TrollInstallerX27.ipa`** del repo TrollStore27 y abrilo con AltStore/SideStore (la firma gratis dura 7 días; alcanza para instalar TrollStore).
3. Abrí **TrollInstallerX27** → *Install TrollStore*. TrollStore queda instalado y registrado como persistence helper (si una app deja de abrir: botón *Refresh App Registrations*).
4. Compilá **`BSDodge.dylib`** (WSL2 `make` o GitHub Actions → artifact `BSDodge-dylib`).
5. **Ruta A — TrollFools (fácil)**: instalá `TrollFools.ipa` con TrollStore (`github.com/Lessica/TrollFools/releases`) → abrí TrollFools → Brawl Stars → *Inject* → elegí `BSDodge.dylib` → reiniciá el juego.
6. **Ruta B — IPA parcheada (si TrollFools falla en tu 27.x)**: en WSL2/macOS, con un IPA desencriptado de Brawl Stars:

   ```bash
   bash scripts/patch_ipa.sh BrawlStars_dec.ipa BSDodge.dylib BSDodge-patched.ipa
   ```

   Eso inyecta la dylib en el ejecutable (`scripts/inject_dylib.py`, Python puro, sin herramientas extra), copia la dylib al .app y firma con `ldid`. El IPA resultante se abre con **TrollStore** y no vence.
7. Al abrir el juego tiene que aparecer el botón **BS**. Si no aparece, mirá Console.app / `idevicesyslog` y buscá `[BSDodge]`.

Verificá que el bundle id coincida con tu IPA (`Payload/Brawl Stars.app/Info.plist` → CFBundleIdentifier). Si TrollFools falla por arquitectura, cambiá `ARCHS = arm64` en el Makefile.

## Orden de trabajo (para no frustrarte)

1. **Compilar tal cual** y verificar en Console.app (o `idevicesyslog`) que aparezca: `[BSDodge] loop 30 Hz iniciado`. Si no aparece, la inyección falló (firma/arquitectura/bundle id).
2. **Dump**: Il2CppDumper sobre el ejecutable (`laser`) + `Data/Managed/Metadata/global-metadata.dat` → `dump.cs`. Buscá la clase del jugador local, la de batalla y la lista de proyectiles; completá **solo** `src/Offsets.hpp`.
3. **Verificá con NSLog**: que `layout OK` salga una vez y que `battleInstance()` no sea null. Si no tenés singleton estático, implementá `battleInstance()` (GameManager o hook al update con Dobby).
4. Recién ahí probá autododge en modo entrenamiento. Ajustá `DEFAULT_SPEED`, `SELF_RADIUS`, radio de proyectil.
5. Extras: xray (el vector `readPlayers` ya trae a todos; filtrá por visibilidad real o forzá el flag del arbusto), killaura (escribí aim + flag de ataque cuando `d < 3`).

## Datos del dump que ya están cableados

- `List<T>` IL2CPP: `_items` en +0x10, `_size` (int) en +0x18.
- Array IL2CPP: data en +0x20 (header 0x10 + bounds ptr 0x10 + length 0x18).
- Vector2: x en +0, y en +4 (si tu pos es Vector3, igual x/y son +0/+4).

## Notas

- Todo corre en el hilo principal (NSTimer + NSRunLoopCommonModes): leer/escribir IL2CPP así evita crashes raros de hilos. Si después hookeás con Dobby, mové la lógica fuera del main o protegé con `@autoreleasepool`.
- Sin jailbreak no hay Substrate: el arranque es un `__attribute__((constructor))` de la dylib (ya incluido).
- Defaults: perfil suave (`smooth 0.55`, `lookahead 0.45`). Para "rage" subí smooth a ~0.15 y lookahead a 0.6.
- Probá en cuenta secundaria; los inputs son del cliente, pero Supercell también cruza resultados.

[exit 0]
{"type":"terminal","terminalId":"55451c60-dd31-4880-aedd-f06e291378f9"}
