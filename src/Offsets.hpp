#pragma once
// ═══════════════════════════════════════════════════════════════════════════
//  ESTE ES EL ÚNICO ARCHIVO QUE TENÉS QUE EDITAR CON TU dump.cs
//  (Il2CppDumper: dump.cs + script.json). Se resuelve por NOMBRE en runtime:
//  los offsets numéricos NO se escriben acá → sobrevive a updates mientras
//  Supercell no renombre los campos.
//  Formato: namespace vacío "" si tu dump.cs no muestra namespace.
// ═══════════════════════════════════════════════════════════════════════════

// ── Jugador / entidad ──────────────────────────────────────────────────────
constexpr const char* N_PLAYER_NS  = "";
constexpr const char* N_PLAYER     = "Player";       // TODO: tu clase de jugador
constexpr const char* N_POS        = "pos";          // TODO: Vector2/Vector3 (x en +0, y en +4)
constexpr const char* N_MOVE       = "moveInput";    // TODO: Vector2 que escribe el joystick
constexpr const char* N_AIM        = "";             // opcional: Vector2 de apuntado; "" = sin aim
constexpr const char* N_TEAM       = "team";         // TODO: int (equipo)
constexpr const char* N_HP         = "hp";           // TODO: float (vida; <=0 = muerto)

// ── Batalla ────────────────────────────────────────────────────────────────
constexpr const char* N_BATTLE_NS   = "";
constexpr const char* N_BATTLE      = "Battle";      // TODO: tu clase de batalla/partida
constexpr const char* N_BATTLE_INST = "";            // TODO: singleton estático (ej. "_instance")
constexpr const char* N_ME          = "localPlayer"; // TODO: ref al jugador local
constexpr const char* N_PLAYERS     = "players";     // TODO: List<Player*>
constexpr const char* N_SHOTS       = "";            // TODO: List<Projectile*>; "" = sin autododge

// ── Proyectil ──────────────────────────────────────────────────────────────
constexpr const char* N_SHOT_NS    = "";
constexpr const char* N_SHOT       = "Projectile";   // TODO
constexpr const char* N_SHOT_POS   = "pos";          // TODO
constexpr const char* N_SHOT_VEL   = "vel";          // TODO ("" = proyectiles estáticos)
constexpr const char* N_SHOT_RAD   = "radius";       // TODO ("" = 0.6 por defecto)
constexpr const char* N_SHOT_TEAM  = "ownerTeam";    // TODO ("" = todos peligrosos)
constexpr const char* N_SHOT_ALIVE = "active";       // TODO ("" = no filtrar)

// ── Constantes de juego (ajustá si tu dump tiene los valores reales) ───────
constexpr float DEFAULT_SPEED = 4.5f;   // unidades/s
constexpr float SELF_RADIUS   = 0.35f;  // hitbox propia
constexpr float PROJ_SPEED    = 14.0f;  // u/s típica para el aim predictivo
