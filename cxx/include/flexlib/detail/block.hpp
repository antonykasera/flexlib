/**
 * @file block.hpp
 * @brief Array and span forms of the block members, and coefficient
 * parameters, shared by the classes
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLEXLIB_DETAIL_BLOCK_HPP
#define FLEXLIB_DETAIL_BLOCK_HPP

#if __cplusplus < 201703L
#error "the flexlib C++ headers need C++17 or later"
#endif

#include "fm_fixed.h"
#include "fx_arch.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#if __cplusplus >= 202002L
#include <span>
#endif

namespace flexlib::detail {

/** Adds `process(x, y)` for raw arrays, std::array and C++20 std::span to D,
 * which writes at most $ceil(n Up / Down)$ outputs for n inputs. */
template <class D, typename Tin, typename Tout = Tin, uint32_t Up = 1U,
          uint32_t Down = 1U>
class Block {
  static constexpr std::size_t out_max(std::size_t n) noexcept {
    return (n * Up + Down - 1U) / Down;
  }

public:
  /** Process the N samples of x into y. */
  template <std::size_t N, std::size_t K>
  decltype(auto) process(const Tin (&x)[N], Tout (&y)[K]) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    static_assert(K >= out_max(N), "y is shorter than the outputs of x");
    return self().process(x, y, static_cast<uint32_t>(N));
  }
  /** Process the N samples of x into y. */
  template <std::size_t N, std::size_t K>
  decltype(auto) process(const std::array<Tin, N> &x,
                         std::array<Tout, K> &y) noexcept {
    static_assert(N <= UINT32_MAX, "a block holds at most 2^32 - 1 samples");
    static_assert(K >= out_max(N), "y is shorter than the outputs of x");
    return self().process(x.data(), y.data(), static_cast<uint32_t>(N));
  }
#if __cplusplus >= 202002L
  /** Process x into y, which must have room for the outputs. */
  decltype(auto) process(std::span<const Tin> x, std::span<Tout> y) noexcept {
    FX_ASSERT(x.size() <= UINT32_MAX && y.size() >= out_max(x.size()));
    return self().process(x.data(), y.data(), static_cast<uint32_t>(x.size()));
  }
#endif

private:
  D &self() noexcept { return static_cast<D &>(*this); }
};

/** N coefficients, from a named array or std::array, that the C object keeps
 * a pointer to. A temporary does not compile. */
template <typename T, std::size_t N> class Kept {
public:
  /** The coefficients in a. */
  constexpr Kept(const T (&a)[N]) noexcept : p_(a) {}
  /** The coefficients in a. */
  constexpr Kept(const std::array<T, N> &a) noexcept : p_(a.data()) {}
  Kept(const T (&&a)[N]) = delete;
  Kept(const std::array<T, N> &&a) = delete;
  /** The first coefficient. */
  constexpr const T *data() const noexcept { return p_; }

private:
  const T *p_;
};

/** N coefficients, from an array, std::array or temporary, that the C
 * object copies. */
template <typename T, std::size_t N> class Copied {
public:
  /** The coefficients in a. */
  constexpr Copied(const T (&a)[N]) noexcept : p_(a) {}
  /** The coefficients in a. */
  constexpr Copied(const std::array<T, N> &a) noexcept : p_(a.data()) {}
  /** The first coefficient. */
  constexpr const T *data() const noexcept { return p_; }

private:
  const T *p_;
};

template <typename T> constexpr bool is_q15 = std::is_same_v<T, fm_q15>;
template <typename T>
constexpr bool is_fixed =
    std::is_same_v<T, fm_q15> || std::is_same_v<T, fm_q31>;

} // namespace flexlib::detail

#endif // FLEXLIB_DETAIL_BLOCK_HPP
