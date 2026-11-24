// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -Wunknown-profiles -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles-enforce=std::invalidation -Wunknown-profiles -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -Wunknown-profiles -Wprofile-std-invalidation -Werror=profile-std-invalidation -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -Wunknown-profiles -Wno-profile-std-invalidation -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 %s

// Enforcement of the known profile
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

// Near-miss spelling of the profile name
// no-profiles-warning@+2 {{'profiles::enforce' attribute ignored}}
// expected-warning@+1 {{unknown profile 'std::invalidaton'; did you mean 'std::invalidation'?}}
[[profiles::enforce(std::invalidaton)]];

// Diagnostic group named in a pragma
#pragma clang diagnostic push
#pragma clang diagnostic warning "-Wprofile-std-invalidation"
#pragma clang diagnostic pop

// Suppression of the known profile
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::invalidation)]] void suppressed();

// Suppression of a rule the profile does not have
// no-profiles-warning@+2 {{'profiles::suppress' attribute ignored}}
// expected-warning@+1 {{profile 'std::invalidation' has no rule 'no_such_rule'}}
[[profiles::suppress(std::invalidation, rule: "no_such_rule")]] void unknown_rule();
