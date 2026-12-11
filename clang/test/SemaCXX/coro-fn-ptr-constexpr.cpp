// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -std=c++20 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -std=c++20 -fexperimental-new-constant-interpreter -fsyntax-only -verify %s

class FrameCb;

template <void (*Fn)(FrameCb *)>
inline constexpr bool is_nonnull_resume_v = true;
template <>
inline constexpr bool is_nonnull_resume_v<nullptr> = false;

template <void (*Fn)(FrameCb *) noexcept>
inline constexpr bool is_nonnull_destroy_v = true;
template <>
inline constexpr bool is_nonnull_destroy_v<nullptr> = false;

template <void (*Resume)(FrameCb *), void (*Destroy)(FrameCb *) noexcept>
  requires(is_nonnull_resume_v<Resume> && is_nonnull_destroy_v<Destroy>)
struct FrameCbTarget {};

class FrameCb {
  void *resume_;
  void *destroy_;

protected:
  ~FrameCb() = default;

public:
  template <void (*Resume)(FrameCb *), void (*Destroy)(FrameCb *) noexcept>
  explicit constexpr FrameCb(FrameCbTarget<Resume, Destroy>) noexcept
      : resume_(__builtin_coro_fn_ptr(Resume)),
        destroy_(__builtin_coro_fn_ptr(Destroy)) {}

  FrameCb(const FrameCb &) = delete;
  FrameCb &operator=(const FrameCb &) = delete;

  constexpr void *resume_slot() const noexcept { return resume_; }
  constexpr void *destroy_slot() const noexcept { return destroy_; }
};

void free_resume(FrameCb *) {}
void free_destroy(FrameCb *) noexcept {}

namespace {
void internal_resume(FrameCb *) {}
void internal_destroy(FrameCb *) noexcept {}
} // namespace

// Public inheritance + constinit global
struct PublicOp : FrameCb {
  int payload = 42;
  constexpr PublicOp() noexcept
      : FrameCb(FrameCbTarget<&free_resume, &free_destroy>{}) {}
};

constinit PublicOp g_public_op;
static_assert(bool(PublicOp{}.resume_slot()));
static_assert(bool(PublicOp{}.destroy_slot()));
static_assert(bool(__builtin_coro_fn_ptr(&free_resume)));

// Private inheritance + internal-linkage callbacks
class PrivateOp : private FrameCb {
  int state_ = 7;

  static void on_resume(FrameCb *) {}
  static void on_destroy(FrameCb *) noexcept {}

public:
  constexpr PrivateOp() noexcept
      : FrameCb(FrameCbTarget<&on_resume, &on_destroy>{}) {}
  constexpr int state() const noexcept { return state_; }
};

constinit PrivateOp g_private_op;
constinit FrameCbTarget<&internal_resume, &internal_destroy> g_internal_target;

struct InternalOp : FrameCb {
  constexpr InternalOp() noexcept : FrameCb(g_internal_target) {}
};
constinit InternalOp g_internal_op;

// Multiple inheritance where FrameCb is at non-zero base offset
struct PrefixBase {
  long a = 10;
  long b = 20;
};

struct MultiBaseOp : PrefixBase, FrameCb {
  int tail = 30;
  constexpr MultiBaseOp() noexcept
      : PrefixBase{}, FrameCb(FrameCbTarget<&free_resume, &free_destroy>{}) {}
};

constinit MultiBaseOp g_multi_op;
static_assert(MultiBaseOp{}.a == 10 && MultiBaseOp{}.tail == 30);

// Template operation state + captureless lambda callbacks
template <typename T>
struct TemplateOp : FrameCb {
  T value{};
  static void on_resume(FrameCb *) {}
  static void on_destroy(FrameCb *) noexcept {}
  constexpr explicit TemplateOp(T v) noexcept
      : FrameCb(FrameCbTarget<&on_resume, &on_destroy>{}), value(v) {}
};

constinit TemplateOp<int> g_template_op{99};

struct LambdaOp : FrameCb {
  constexpr LambdaOp() noexcept
      : FrameCb(
            FrameCbTarget<[](FrameCb *) {}, [](FrameCb *) noexcept {}>{}) {}
};

constinit LambdaOp g_lambda_op;

// Constexpr local construction inside a constexpr function
constexpr int make_and_read_local() {
  TemplateOp<int> local{123};
  if (!bool(local.resume_slot()) || !bool(local.destroy_slot()))
    return -1;
  return local.value;
}
static_assert(make_and_read_local() == 123);

// Opaque constant address comparisons (including against nullptr) are rejected in both evaluators
static_assert(__builtin_coro_fn_ptr(&free_resume) != nullptr); // expected-error {{static assertion expression is not an integral constant expression}} \
                                                               // expected-note {{comparison against opaque constant address '&__builtin_coro_fn_ptr(&free_resume)'}}
static_assert(__builtin_coro_fn_ptr(&free_resume) == (void *)&free_resume); // expected-error {{static assertion expression is not an integral constant expression}} \
                                                                            // expected-note {{comparison against opaque constant address '&__builtin_coro_fn_ptr(&free_resume)'}}
static_assert(__builtin_coro_fn_ptr(&free_resume) == __builtin_coro_fn_ptr(&free_destroy)); // expected-error {{static assertion expression is not an integral constant expression}} \
                                                                                            // expected-note {{comparison against opaque constant address '&__builtin_coro_fn_ptr(&free_resume)'}}
static_assert(__builtin_coro_fn_ptr(&free_resume) < __builtin_coro_fn_ptr(&free_destroy)); // expected-error {{static assertion expression is not an integral constant expression}} \
                                                                                           // expected-note-re {{comparison between {{.*}}'&__builtin_coro_fn_ptr(&free_resume)' and '&__builtin_coro_fn_ptr(&free_destroy)' has unspecified value}}

// Weak callbacks may resolve to null at runtime and cannot constant-fold to true
extern void weak_resume(FrameCb *) __attribute__((weak));
static_assert(bool(__builtin_coro_fn_ptr(&weak_resume))); // expected-error {{static assertion expression is not an integral constant expression}}

// Immediate-escalating function escaping through __builtin_coro_fn_ptr is rejected
struct EscapedSlot {
  void *slot;
};
consteval void require_consteval(void *) {}
template <typename T>
constexpr void self_escalating(T *p) { // expected-note 1+ {{declared here}}
  if (p) {
    p->slot = __builtin_coro_fn_ptr(&self_escalating<T>);
    return;
  }
  require_consteval(p);
}
consteval void *leak_immediate() {
  EscapedSlot s{nullptr};
  self_escalating<EscapedSlot>(&s);
  return s.slot;
}
constinit void *g_leaked = leak_immediate(); // expected-error {{variable does not have a constant initializer}} \
                                             // expected-error 0+ {{call to consteval function 'leak_immediate' is not a constant expression}} \
                                             // expected-note {{required by 'constinit' specifier here}} \
                                             // expected-note 1+ {{pointer to a consteval declaration is not a constant expression}}

// Opaque builtin result is not a valid structural class NTTP pointer value
struct PtrBox {
  void *p;
};
template <PtrBox B>
struct NttpConsumer {};
using BadNttp = NttpConsumer<PtrBox{__builtin_coro_fn_ptr(&free_resume)}>; // expected-error {{non-type template argument is not a constant expression}} \
                                                                           // expected-note 0+ {{subexpression not valid in a constant expression}}
