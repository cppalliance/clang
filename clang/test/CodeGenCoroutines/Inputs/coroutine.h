// This is a mock file for <coroutine>.
#pragma once

namespace std {

template <typename R, typename...> struct coroutine_traits {
  using promise_type = typename R::promise_type;
};

template <typename Promise = void> struct coroutine_handle;

template <> struct coroutine_handle<void> {
  static coroutine_handle from_address(void *addr) noexcept {
    coroutine_handle me;
    me.ptr = addr;
    return me;
  }
  void operator()() { resume(); }
  void *address() const noexcept { return ptr; }
  void resume() const { __builtin_coro_resume(ptr); }
  void destroy() const { __builtin_coro_destroy(ptr); }
  bool done() const { return __builtin_coro_done(ptr); }
  coroutine_handle &operator=(decltype(nullptr)) {
    ptr = nullptr;
    return *this;
  }
  coroutine_handle(decltype(nullptr)) : ptr(nullptr) {}
  coroutine_handle() : ptr(nullptr) {}
//  void reset() { ptr = nullptr; } // add to P0057?
  explicit operator bool() const { return ptr; }

protected:
  void *ptr;
};

template <typename Promise> struct coroutine_handle : coroutine_handle<> {
  using coroutine_handle<>::operator=;

  static coroutine_handle from_address(void *addr) noexcept {
    coroutine_handle me;
    me.ptr = addr;
    return me;
  }

  Promise &promise() const {
    return *reinterpret_cast<Promise *>(
        __builtin_coro_promise(ptr, alignof(Promise), false));
  }
  static coroutine_handle from_promise(Promise &promise) {
    coroutine_handle p;
    p.ptr = __builtin_coro_promise(&promise, alignof(Promise), true);
    return p;
  }
};

template <typename _PromiseT>
bool operator==(coroutine_handle<_PromiseT> const &_Left,
                coroutine_handle<_PromiseT> const &_Right) noexcept {
  return _Left.address() == _Right.address();
}

template <typename _PromiseT>
bool operator!=(coroutine_handle<_PromiseT> const &_Left,
                coroutine_handle<_PromiseT> const &_Right) noexcept {
  return !(_Left == _Right);
}

struct noop_coroutine_promise {};

template <>
struct coroutine_handle<noop_coroutine_promise> {
  operator coroutine_handle<>() const noexcept {
    return coroutine_handle<>::from_address(address());
  }

  constexpr explicit operator bool() const noexcept { return true; }
  constexpr bool done() const noexcept { return false; }

  constexpr void operator()() const noexcept {}
  constexpr void resume() const noexcept {}
  constexpr void destroy() const noexcept {}

  noop_coroutine_promise &promise() const noexcept {
    return *static_cast<noop_coroutine_promise *>(
        __builtin_coro_promise(this->__handle_, alignof(noop_coroutine_promise), false));
  }

  constexpr void *address() const noexcept { return __handle_; }

private:
  friend coroutine_handle<noop_coroutine_promise> noop_coroutine() noexcept;

  coroutine_handle() noexcept {
    this->__handle_ = __builtin_coro_noop();
  }

  void *__handle_ = nullptr;
};

using noop_coroutine_handle = coroutine_handle<noop_coroutine_promise>;

inline noop_coroutine_handle noop_coroutine() noexcept { return noop_coroutine_handle(); }

struct suspend_always {
  bool await_ready() noexcept { return false; }
  void await_suspend(coroutine_handle<>) noexcept {}
  void await_resume() noexcept {}
};
struct suspend_never {
  bool await_ready() noexcept { return true; }
  void await_suspend(coroutine_handle<>) noexcept {}
  void await_resume() noexcept {}
};

#if __cplusplus >= 202002L
class frame_cb;

template <void (*_Fn)(frame_cb *)>
inline constexpr bool __is_nonnull_frame_cb_resume_v = true;
template <>
inline constexpr bool __is_nonnull_frame_cb_resume_v<nullptr> = false;

template <void (*_Fn)(frame_cb *) noexcept>
inline constexpr bool __is_nonnull_frame_cb_destroy_v = true;
template <>
inline constexpr bool __is_nonnull_frame_cb_destroy_v<nullptr> = false;

template <void (*_Resume)(frame_cb *), void (*_Destroy)(frame_cb *) noexcept>
  requires(__is_nonnull_frame_cb_resume_v<_Resume> &&
           __is_nonnull_frame_cb_destroy_v<_Destroy>)
struct frame_cb_target {};

class frame_cb {
  [[_Clang::__no_field_protection__]] void *__resume_;
  [[_Clang::__no_field_protection__]] void *__destroy_;

protected:
  ~frame_cb() = default;

public:
  template <void (*_Resume)(frame_cb *), void (*_Destroy)(frame_cb *) noexcept>
  explicit constexpr frame_cb(frame_cb_target<_Resume, _Destroy>) noexcept
      : __resume_(__builtin_coro_fn_ptr(_Resume)),
        __destroy_(__builtin_coro_fn_ptr(_Destroy)) {}

  frame_cb(const frame_cb &) = delete;
  frame_cb &operator=(const frame_cb &) = delete;

  [[nodiscard]] coroutine_handle<> handle() noexcept {
    return coroutine_handle<>::from_address(this);
  }
};
#endif

} // namespace std
