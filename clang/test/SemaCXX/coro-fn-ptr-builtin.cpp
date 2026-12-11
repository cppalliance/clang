// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++17 -fno-spell-checking -fsyntax-only -verify=cxx17 %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++17 -fcoroutines -fcxx-exceptions -fexceptions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fcxx-exceptions -fexceptions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++23 -fcxx-exceptions -fexceptions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i686-pc-windows-msvc -fms-extensions -std=c++20 -fcxx-exceptions -fexceptions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i386-unknown-linux-gnu -std=c++20 -fcxx-exceptions -fexceptions -fsyntax-only -verify %s
// RUN: %clang_analyze_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -DANALYZER_TEST -analyzer-checker=core,debug.ExprInspection -verify=analyzer %s

#if defined(ANALYZER_TEST)

void clang_analyzer_eval(bool);
void analyzer_cb(void *) {}

void test_analyzer() {
  void *p = __builtin_coro_fn_ptr(&analyzer_cb);
  clang_analyzer_eval(p != nullptr); // analyzer-warning {{TRUE}}
}

#elif !defined(__cpp_impl_coroutine) && !__has_builtin(__builtin_coro_resume)

#if __has_builtin(__builtin_coro_fn_ptr)
#error "__builtin_coro_fn_ptr should not be available without coroutines"
#endif

#if __has_constexpr_builtin(__builtin_coro_fn_ptr)
#error "__builtin_coro_fn_ptr should not be a constexpr builtin without coroutines"
#endif

void plain_cb(void *) {}
void test_disabled() {
  (void)__builtin_coro_fn_ptr(&plain_cb); // cxx17-error {{use of undeclared identifier '__builtin_coro_fn_ptr'}}
}

#else

#if !__has_builtin(__builtin_coro_fn_ptr)
#error "expected __has_builtin(__builtin_coro_fn_ptr)"
#endif

#if !__has_constexpr_builtin(__builtin_coro_fn_ptr)
#error "expected __has_constexpr_builtin(__builtin_coro_fn_ptr)"
#endif

struct Frame;

void valid_void_ptr(void *) {}
void valid_frame_ptr(Frame *) {}
void valid_noexcept(Frame *) noexcept {}

namespace {
void internal_linkage_cb(Frame *) noexcept {}
} // namespace

struct CallbackHolder {
  static void static_cb(Frame *) {}
  void member_cb(Frame *) {}
};

template <typename T>
void fn_template_cb(T *) {}

template <typename T>
struct DependentOp {
  static int odr_check;
  static void on_resume(Frame *) {
    // Instantiating on_resume<void> forms an invalid type int& to verify ODR-use.
    typename T::type x = 0; // expected-error {{type 'void' cannot be used prior to '::'}}
    (void)x;
  }
};

template <typename T>
struct ValidDependentOp {
  static void on_resume(Frame *) {}
  static void on_destroy(Frame *) noexcept {}
};

template <void (*Resume)(Frame *), void (*Destroy)(Frame *) noexcept>
struct TargetBinder {
  void *r;
  void *d;
  TargetBinder()
      : r(__builtin_coro_fn_ptr(Resume)),
        d(__builtin_coro_fn_ptr(Destroy)) {}
};

template <typename T, void (*Fn)(T *)>
void *dependent_type_nttp() {
  return __builtin_coro_fn_ptr(Fn);
}

#if __cplusplus >= 202002L
template <auto Fn>
void *auto_nttp() {
  return __builtin_coro_fn_ptr(Fn); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'int (*)(Frame *)'}}
}
#endif

template <int (*Bad)(Frame *)>
void uninstantiated_bad_nttp_is_deferred() {
  (void)__builtin_coro_fn_ptr(Bad);
}

template <typename T>
void *instantiation_dependent_comma() {
  return __builtin_coro_fn_ptr(((false ? throw(T() + 1) : (void)0), &valid_frame_ptr));
}

int wrong_ret(Frame *) { return 0; }
void wrong_zero_args() {}
void wrong_two_args(Frame *, int) {}
void wrong_int_arg(int) {}
void wrong_fn_ptr_arg(void (*)()) {}
void wrong_variadic(Frame *, ...) {}
void wrong_addrspace_arg(__attribute__((address_space(1))) Frame *) {}
#if defined(__x86_64__) || defined(__i386__)
struct InterruptFrame;
__attribute__((interrupt)) void wrong_interrupt_cb(InterruptFrame *) {}
#endif

void overloaded_cb(Frame *) {} // #ovl1
void overloaded_cb(int) {} // #ovl2

void deleted_cb(Frame *) = delete; // expected-note {{'deleted_cb' has been explicitly marked deleted here}}

void disabled_enable_if(Frame *) __attribute__((enable_if(false, "disabled")));

#if __cplusplus >= 202002L
template <typename T>
void unsatisfied_requires(Frame *) // #unsat_tmpl
  requires(sizeof(T) > 100)
{}

template <typename T>
struct UnsatisfiedHolder {
  static void cb(Frame *)
    requires(sizeof(T) > 100) // #unsat_mem
  {}
};

consteval void consteval_cb(Frame *) {} // #consteval_decl

consteval void test_consteval_in_immediate_ctx() {
  (void)__builtin_coro_fn_ptr(&consteval_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must not refer to a consteval or immediate function}}
}

consteval void must_be_compile_time(void *) {}
template <typename T>
constexpr void immediate_escalating_cb(T *p) { // #imm_esc_decl
  must_be_compile_time(p); // #imm_esc_body
}

template <typename U>
struct UnevaluatedBodyHolder {
  static constexpr void cb(Frame *) {
    typename U::nonexistent x = 0;
    (void)x;
  }
};

template <typename T>
concept CanFormCoroFnPtr = requires { __builtin_coro_fn_ptr(&T::cb); };

static_assert(CanFormCoroFnPtr<UnevaluatedBodyHolder<int>>);
#endif

#if __cplusplus >= 202302L
struct ExplicitObjectCallbacks {
  void explicit_cb(this Frame *) {}
};
#endif

#if defined(_MSC_VER) && defined(_M_IX86)
void __stdcall stdcall_cb(Frame *) {}
void __fastcall fastcall_cb(Frame *) {}
void __vectorcall vectorcall_cb(Frame *) {}
void __cdecl cdecl_cb(Frame *) {}
#endif

#if defined(__i386__) && !defined(_MSC_VER)
__attribute__((regparm(0))) void regparm0_cb(Frame *) {}
__attribute__((regparm(1))) void regparm_cb(Frame *) {}
__attribute__((fastcall)) void gnu_fastcall_cb(Frame *) {}
#endif

void test_valid() {
  void *p1 = __builtin_coro_fn_ptr(valid_void_ptr);
  void *p2 = __builtin_coro_fn_ptr(&valid_frame_ptr);
  void *p3 = __builtin_coro_fn_ptr(&valid_noexcept);
  void *p4 = __builtin_coro_fn_ptr(&internal_linkage_cb);
  void *p5 = __builtin_coro_fn_ptr(&CallbackHolder::static_cb);
  void *p6 = __builtin_coro_fn_ptr(&fn_template_cb<Frame>);
  void *p7 = __builtin_coro_fn_ptr((void (*)(Frame *))&overloaded_cb);
  void *p8 = __builtin_coro_fn_ptr(+[](Frame *) {});

  constexpr void (*kConstFn)(Frame *) = &valid_frame_ptr;
  void *p9 = __builtin_coro_fn_ptr(kConstFn);

  TargetBinder<&ValidDependentOp<int>::on_resume,
               &ValidDependentOp<int>::on_destroy>
      b1;
  void *p10 = dependent_type_nttp<Frame, &valid_frame_ptr>();

#if __cplusplus >= 202002L
  TargetBinder<[](Frame *) {}, [](Frame *) noexcept {}> b2;
  (void)b2;
#endif

#if __cplusplus >= 202302L
  void *p_exp = __builtin_coro_fn_ptr(&ExplicitObjectCallbacks::explicit_cb);
  (void)p_exp;
#endif

#if defined(__i386__) && !defined(_MSC_VER)
  void *p_rp0 = __builtin_coro_fn_ptr(&regparm0_cb);
  (void)p_rp0;
#endif

  void *p11 = instantiation_dependent_comma<int>();
  (void)p11;

#if defined(_MSC_VER) && defined(_M_IX86)
  void *pm = __builtin_coro_fn_ptr(&cdecl_cb);
  (void)pm;
#endif

  (void)p1;
  (void)p2;
  (void)p3;
  (void)p4;
  (void)p5;
  (void)p6;
  (void)p7;
  (void)p8;
  (void)p9;
  (void)b1;
  (void)p10;
}

void test_odr_instantiation() {
  // Referencing DependentOp<void>::on_resume must mark it referenced and instantiate it.
  (void)__builtin_coro_fn_ptr(&DependentOp<void>::on_resume); // expected-note {{in instantiation of member function 'DependentOp<void>::on_resume' requested here}}
}

void test_errors(void (*runtime_fn)(Frame *), CallbackHolder &holder) {
  (void)__builtin_coro_fn_ptr(); // expected-error {{too few arguments to function call, expected 1, have 0}}
  (void)__builtin_coro_fn_ptr(&valid_void_ptr, &valid_void_ptr); // expected-error {{too many arguments to function call, expected 1, have 2}}

  int local_int = 0;
  void *opaque_ptr = &local_int;
  (void)__builtin_coro_fn_ptr(42); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'int'}}
  (void)__builtin_coro_fn_ptr(opaque_ptr); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void *'}}
  (void)__builtin_coro_fn_ptr(nullptr); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'std::nullptr_t'}}

  (void)__builtin_coro_fn_ptr(&wrong_ret); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'int (*)(Frame *)'}}
  (void)__builtin_coro_fn_ptr(&wrong_zero_args); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)()'}}
  (void)__builtin_coro_fn_ptr(&wrong_two_args); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *, int)'}}
  (void)__builtin_coro_fn_ptr(&wrong_int_arg); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(int)'}}
  (void)__builtin_coro_fn_ptr(&wrong_fn_ptr_arg); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(void (*)())'}}
  (void)__builtin_coro_fn_ptr(&wrong_variadic); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *, ...)'}}
  (void)__builtin_coro_fn_ptr(&wrong_addrspace_arg); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(__attribute__((address_space(1))) Frame *)'}}
#if defined(__x86_64__) || defined(__i386__)
  (void)__builtin_coro_fn_ptr(&wrong_interrupt_cb); // expected-error-re {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (InterruptFrame *){{.*}}'}}
#endif
  (void)__builtin_coro_fn_ptr(&CallbackHolder::member_cb); // expected-error-re {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (CallbackHolder::*)(Frame *){{.*}}'}}
  (void)__builtin_coro_fn_ptr(holder.member_cb); // expected-error {{reference to non-static member function must be called}}

  (void)__builtin_coro_fn_ptr(overloaded_cb); // expected-error {{reference to overloaded function could not be resolved; did you mean to call it?}} \
                                              // expected-note@#ovl1 {{possible target for call}} \
                                              // expected-note@#ovl2 {{possible target for call}}

  void (*nonconst_fn)(Frame *) = &valid_frame_ptr;
  constexpr void (*invalid_recovery_fn)(Frame *) = &wrong_ret; // expected-error {{cannot initialize a variable of type 'void (*const)(Frame *)' with an rvalue of type 'int (*)(Frame *)'}}
  (void)__builtin_coro_fn_ptr(invalid_recovery_fn);
  (void)__builtin_coro_fn_ptr(runtime_fn); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a constant pointer to a function}}
  (void)__builtin_coro_fn_ptr(nonconst_fn); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a constant pointer to a function}}
  (void)__builtin_coro_fn_ptr(static_cast<void (*)(Frame *)>(nullptr)); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a constant pointer to a function}}
  (void)__builtin_coro_fn_ptr(reinterpret_cast<void (*)(Frame *)>(&wrong_ret)); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a constant pointer to a function}}

  (void)__builtin_coro_fn_ptr(&deleted_cb); // expected-error {{attempt to use a deleted function}}
  (void)__builtin_coro_fn_ptr(&disabled_enable_if); // expected-error {{cannot take address of function 'disabled_enable_if' because it has one or more non-tautological enable_if conditions}}

#if __cplusplus >= 202002L
  (void)__builtin_coro_fn_ptr(&unsatisfied_requires<int>); // expected-error {{reference to overloaded function could not be resolved; did you mean to call it?}} \
                                                           // expected-note@#unsat_tmpl {{possible target for call}}
  (void)__builtin_coro_fn_ptr(&UnsatisfiedHolder<int>::cb); // expected-error {{invalid reference to function 'cb': constraints not satisfied}} \
                                                            // expected-note@#unsat_mem {{because 'sizeof(int) > 100' (4 > 100) evaluated to false}}
  (void)__builtin_coro_fn_ptr(&consteval_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must not refer to a consteval or immediate function}} \
                                              // expected-error {{cannot take address of consteval function 'consteval_cb' outside of an immediate invocation}} \
                                              // expected-note@#consteval_decl {{declared here}}
  (void)__builtin_coro_fn_ptr(&immediate_escalating_cb<Frame>); // expected-error {{argument to '__builtin_coro_fn_ptr' must not refer to a consteval or immediate function}} \
                                                                // expected-error {{cannot take address of immediate function 'immediate_escalating_cb<Frame>' outside of an immediate invocation}} \
                                                                // expected-note@#imm_esc_decl {{declared here}} \
                                                                // expected-note@#imm_esc_body {{'immediate_escalating_cb<Frame>' is an immediate function because its body contains a call to a consteval function 'must_be_compile_time' and that call is not a constant expression}}
  (void)auto_nttp<&wrong_ret>(); // expected-note {{in instantiation of function template specialization 'auto_nttp<&wrong_ret>' requested here}}
#endif

#if defined(_MSC_VER) && defined(_M_IX86)
  (void)__builtin_coro_fn_ptr(&stdcall_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *) __attribute__((stdcall))'}}
  (void)__builtin_coro_fn_ptr(&fastcall_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *) __attribute__((fastcall))'}}
  (void)__builtin_coro_fn_ptr(&vectorcall_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *) __attribute__((vectorcall))'}}
#endif

#if defined(__i386__) && !defined(_MSC_VER)
  (void)__builtin_coro_fn_ptr(&regparm_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *) __attribute__((regparm (1)))'}}
  (void)__builtin_coro_fn_ptr(&gnu_fastcall_cb); // expected-error {{argument to '__builtin_coro_fn_ptr' must be a function or pointer to function of type 'void (T *)' with C calling convention, not 'void (*)(Frame *) __attribute__((fastcall))'}}
#endif
}

#endif
