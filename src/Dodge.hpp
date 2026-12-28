#pragma once
// ─────────────────────────────────────────────────────────────────────────────
//  Lógica pura (sin UIKit, sin IL2CPP) → fácil de testear y de reusar.
// ─────────────────────────────────────────────────────────────────────────────
#include <cmath>
#include <vector>

struct V2 { float x = 0.f, y = 0.f; };
inline V2 operator+(V2 a, V2 b) { return { a.x + b.x, a.y + b.y }; }
inline V2 operator-(V2 a, V2 b) { return { a.x - b.x, a.y - b.y }; }
inline V2 operator*(V2 a, float s) { return { a.x * s, a.y * s }; }
inline float len(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline V2 norm(V2 a) { float l = len(a); return l > 1e-4f ? a * (1.f / l) : V2{}; }
inline V2 lerp(V2 a, V2 b, float t) { return a + (b - a) * t; }

struct Shot {            // proyectil / área peligrosa (coords de mundo)
  V2 pos{};
  V2 vel{};              // unidades/s (0 si es área estática)
  float radius = 0.6f;   // radio de impacto
};

struct Walk {            // opcional: navegabilidad + sesgo de objetivo
  bool (*free)(V2) = nullptr;   // devolvé false en pared/borde
  V2 goal{};
  float goalWeight = 0.f;       // 0 = sin sesgo; 0.2–1.0 recomendado
};

struct Params {
  float speed = 4.5f;           // velocidad del brawler (u/s)
  float lookahead = 0.45f;      // horizonte de predicción (s)
  float smooth = 0.55f;         // 0 = instantáneo · 1 = como el joystick actual
  float pingComp = 0.03f;       // compensación de ping (s)
  float dangerWeight = 400.f;
  float selfRadius = 0.35f;     // hitbox propia
  int   dirs = 16;              // candidatas alrededor del círculo
};

// Devuelve el vector de movimiento ideal (longitud 0..1).
inline V2 solve(const Params& P, V2 pos, V2 curInput,
                const std::vector<Shot>& shots, const Walk& walk,
                float* costOut = nullptr) {
  if (P.dirs < 4 || P.dirs > 32) return curInput;
  const float T = P.lookahead + P.pingComp;
  V2 best{}; float bestCost = 1e30f;
  const V2 goalDir = walk.goalWeight > 0.f ? norm(walk.goal - pos) : V2{};

  for (int i = 0; i < P.dirs; ++i) {
    const float a = 6.2831853f * (float)i / (float)P.dirs;
    const V2 dir{ std::cos(a), std::sin(a) };
    const V2 dst = pos + dir * (P.speed * T);
    float cost = 0.f;

    if (walk.free && !walk.free(dst)) cost += 50.f;   // pared / fuera de mapa

    for (const Shot& s : shots) {
      // rayo relativo (nuestro movimiento - movimiento del proyectil)
      const V2 relPos = (pos - s.pos) + s.vel * P.pingComp;
      const V2 relVel = dir * P.speed - s.vel;
      const float R = s.radius + P.selfRadius;
      const float A = dot(relVel, relVel);
      const float B = dot(relPos, relVel);
      const float C = dot(relPos, relPos) - R * R;
      float tHit = -1.f;
      if (C <= 0.f) {
        tHit = 0.f;                       // ya estás dentro del radio
      } else if (A > 1e-6f) {
        const float disc = B * B - A * C;
        if (disc >= 0.f) {
          const float t = (-B - std::sqrt(disc)) / A;
          if (t >= 0.f && t <= T) tHit = t;
        }
      }
      if (tHit >= 0.f) {
        const float w = (T - tHit) / T;   // impacto temprano = más peligro
        cost += P.dangerWeight * w * w;
      }
    }

    if (walk.goalWeight > 0.f)
      cost += (1.f - dot(dir, goalDir)) * 12.f * walk.goalWeight;

    if (cost < bestCost) { bestCost = cost; best = dir; }
  }

  V2 out = best;
  if (len(curInput) > 0.05f) out = norm(lerp(best, norm(curInput), P.smooth));
  if (costOut) *costOut = bestCost;
  return out;
}

// Dónde apuntar para impactar a un objetivo en movimiento.
inline V2 predictAim(V2 me, V2 target, V2 targetVel, float projSpeed) {
  const float t = projSpeed > 1e-3f ? len(target - me) / projSpeed : 0.f;
  return target + targetVel * t;
}
