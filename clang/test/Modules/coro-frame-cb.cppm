// RUN: rm -rf %t
// RUN: split-file %s %t
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 %t/frame_cb.cppm -emit-module-interface -o %t/frame_cb.pcm
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 %t/use.cpp -fmodule-file=frame_cb=%t/frame_cb.pcm -fsyntax-only -verify
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter %t/frame_cb.cppm -emit-module-interface -o %t/frame_cb.bc.pcm
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter %t/use.cpp -fmodule-file=frame_cb=%t/frame_cb.bc.pcm -fsyntax-only -verify

//--- frame_cb.cppm
export module frame_cb;

export class ModFrameCb;

export template <void (*Resume)(ModFrameCb *),
                 void (*Destroy)(ModFrameCb *) noexcept>
struct ModFrameCbTarget {};

export class ModFrameCb {
  void *resume_;
  void *destroy_;

protected:
  ~ModFrameCb() = default;

public:
  template <void (*Resume)(ModFrameCb *),
            void (*Destroy)(ModFrameCb *) noexcept>
  explicit constexpr ModFrameCb(ModFrameCbTarget<Resume, Destroy>) noexcept
      : resume_(__builtin_coro_fn_ptr(Resume)),
        destroy_(__builtin_coro_fn_ptr(Destroy)) {}

  ModFrameCb(const ModFrameCb &) = delete;
  ModFrameCb &operator=(const ModFrameCb &) = delete;

  constexpr bool valid() const noexcept {
    return bool(resume_) && bool(destroy_);
  }
};

export inline void mod_resume(ModFrameCb *) {}
export inline void mod_destroy(ModFrameCb *) noexcept {}

export struct ModOp : ModFrameCb {
  int value = 64;
  constexpr ModOp() noexcept
      : ModFrameCb(ModFrameCbTarget<&mod_resume, &mod_destroy>{}) {}
};

export inline constinit ModOp g_exported_op;

export template <typename T>
struct ModTemplateOp : ModFrameCb {
  T item;
  static void on_resume(ModFrameCb *) {}
  static void on_destroy(ModFrameCb *) noexcept {}
  constexpr explicit ModTemplateOp(T v) noexcept
      : ModFrameCb(ModFrameCbTarget<&on_resume, &on_destroy>{}), item(v) {}
};

//--- use.cpp
// expected-no-diagnostics
import frame_cb;

static_assert(ModOp{}.valid());
static_assert(ModOp{}.value == 64);

void local_resume(ModFrameCb *) {}
void local_destroy(ModFrameCb *) noexcept {}

struct ImporterOp : ModFrameCb {
  constexpr ImporterOp() noexcept
      : ModFrameCb(ModFrameCbTarget<&local_resume, &local_destroy>{}) {}
};

constinit ImporterOp g_importer_op;
constinit ModTemplateOp<int> g_mod_tmpl_op{7};
static_assert(ModTemplateOp<int>{9}.valid());
static_assert(ImporterOp{}.valid());
