#pragma once

#include <cstddef>  // IWYU pragma: keep
#include <optional> // IWYU pragma: keep
#include <variant>  // IWYU pragma: keep

/// Returns a pointer to either T or NULL
#define VGET(T, X)                                                       \
    std::get_if<static_cast<std::size_t>(_variant_tag_namespace_::T)>(X)

/// Returns optional<T*> where T* is valid
#define VGET_OPT(T, X)                                                    \
    ([](const auto x) noexcept {                                          \
        auto t = VGET(T, x);                                              \
        if (t)                                                            \
            return std::optional{t};                                      \
        else                                                              \
            return static_cast<std::optional<decltype(t)>>(std::nullopt); \
    })(X)

/// Runs a switch statement over X with typename D
#define VSWITCH(X, D, ...)                                            \
    {                                                                 \
        auto &_VSWITCH_OBJ_ = (X);                                    \
        switch (static_cast<_variant_tag_namespace_::D>((X).index())) \
            __VA_ARGS__                                               \
    }

/// Case statement, X is a T*
#define VCASE(T, X, ...)                  \
    case _variant_tag_namespace_::T: {    \
        auto X = VGET(T, &_VSWITCH_OBJ_); \
        __VA_ARGS__                       \
        break;                            \
    }


/// Creates a Sum Type with name "Name" and specified variants
#define SUMTYPE(Name, ...)                  \
    typedef std::variant<__VA_ARGS__> Name; \
    namespace _variant_tag_namespace_ {     \
    enum class Name { __VA_ARGS__ };        \
    }
