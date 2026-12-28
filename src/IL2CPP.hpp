#pragma once
// ─────────────────────────────────────────────────────────────────────────────
//  Mini-resolver IL2CPP: usa los símbolos il2cpp_* que exporta el ejecutable
//  de Brawl Stars ("laser"). Nada de offsets hardcodeados: todo por NOMBRE.
// ─────────────────────────────────────────────────────────────────────────────
#include <dlfcn.h>
#include <cstdint>
#include <cstddef>

struct Il2CppClass;
struct Il2CppObject;

struct Il2CppApi {
  void*  (*domain_get)();
  void** (*domain_get_assemblies)(void*, size_t*);
  void*  (*assembly_get_image)(void*);
  void*  (*class_from_name)(void*, const char*, const char*);
  void*  (*class_get_field_from_name)(void*, const char*);
  size_t (*field_get_offset)(void*);
  void   (*field_static_get_value)(void*, void*);
  bool ok = false;
};

inline Il2CppApi& api() {
  static Il2CppApi a = []() {
    Il2CppApi x{};
    x.domain_get              = reinterpret_cast<decltype(x.domain_get)>(dlsym(RTLD_DEFAULT, "il2cpp_domain_get"));
    x.domain_get_assemblies   = reinterpret_cast<decltype(x.domain_get_assemblies)>(dlsym(RTLD_DEFAULT, "il2cpp_domain_get_assemblies"));
    x.assembly_get_image      = reinterpret_cast<decltype(x.assembly_get_image)>(dlsym(RTLD_DEFAULT, "il2cpp_assembly_get_image"));
    x.class_from_name         = reinterpret_cast<decltype(x.class_from_name)>(dlsym(RTLD_DEFAULT, "il2cpp_class_from_name"));
    x.class_get_field_from_name = reinterpret_cast<decltype(x.class_get_field_from_name)>(dlsym(RTLD_DEFAULT, "il2cpp_class_get_field_from_name"));
    x.field_get_offset        = reinterpret_cast<decltype(x.field_get_offset)>(dlsym(RTLD_DEFAULT, "il2cpp_field_get_offset"));
    x.field_static_get_value  = reinterpret_cast<decltype(x.field_static_get_value)>(dlsym(RTLD_DEFAULT, "il2cpp_field_static_get_value"));
    x.ok = x.domain_get && x.domain_get_assemblies && x.assembly_get_image &&
           x.class_from_name && x.class_get_field_from_name && x.field_get_offset;
    return x;
  }();
  return a;
}

// Busca la clase en TODAS las imágenes (no importa de qué assembly venga).
inline Il2CppClass* findClass(const char* ns, const char* name) {
  auto& a = api();
  if (!a.ok || !name || !*name) return nullptr;
  size_t n = 0;
  void** asms = a.domain_get_assemblies(a.domain_get(), &n);
  if (!asms) return nullptr;
  for (size_t i = 0; i < n; ++i) {
    void* img = a.assembly_get_image(asms[i]);
    if (!img) continue;
    void* k = a.class_from_name(img, ns ? ns : "", name);
    if (k) return reinterpret_cast<Il2CppClass*>(k);
  }
  return nullptr;
}

inline size_t fieldOffset(Il2CppClass* k, const char* name) {
  auto& a = api();
  if (!a.ok || !k || !name || !*name) return 0;
  void* f = a.class_get_field_from_name(reinterpret_cast<void*>(k), name);
  return f ? a.field_get_offset(f) : 0;
}

// Lee un campo estático de tipo puntero/objeto (singletons).
inline bool staticPtr(Il2CppClass* k, const char* name, void** out) {
  auto& a = api();
  if (!a.ok || !k || !name || !*name || !a.field_static_get_value) return false;
  void* f = a.class_get_field_from_name(reinterpret_cast<void*>(k), name);
  if (!f) return false;
  void* v = nullptr;
  a.field_static_get_value(f, &v);
  if (out) *out = v;
  return v != nullptr;
}

template <typename T>
inline T read(void* obj, size_t off) {
  return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(obj) + off);
}
template <typename T>
inline void write(void* obj, size_t off, T v) {
  *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(obj) + off) = v;
}
  namespace il2 {
  using ::api;
  using ::findClass;
  using ::fieldOffset;
  using ::staticPtr;
  using ::read;
  using ::write;
} // namespace il2
