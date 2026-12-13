//
// Created by muham on 13.12.2026.
//

#ifndef TLX_DETAIL_RANDOM_HPP
#define TLX_DETAIL_RANDOM_HPP

#include <tlx/_detail/flags.hpp>
#include <cstdint>
#if defined(_MSC_VER) && !defined(__CUDA_ARCH__)
    #include <intrin.h>
#endif //#if defined(_MSC_VER) && !defined(__CUDA_ARCH__)

namespace tlx {
    /**
     * @brief Represents a block of four 32-bit unsigned integers.
     *
     * Used to store a 128-bit output block consisting of four
     * independent 32-bit values.
     */
    struct uint4x32 {
        uint32_t v[4];
    };

    /**
     * @brief Represents an unsigned 128-bit integer.
     *
     * Since standard C++ does not provide a portable 128-bit
     * integer type, the value is represented using two 64-bit
     * unsigned integers.
     *
     * @param lo Lower 64 bits of the value.
     * @param hi Upper 64 bits of the value.
     */
    struct uint128 {
        std::uint64_t lo;
        std::uint64_t hi;
    };

    /**
     * @brief Multiplies two 64-bit unsigned integers and returns
     *        the full 128-bit product.
     *
     * Uses platform-specific implementations to efficiently
     * calculate the lower and upper 64-bit portions of the product.
     *
     * Supported implementations:
     * - CUDA: Uses the __umul64hi() intrinsic.
     * - MSVC x64: Uses the _umul128() intrinsic.
     * - GCC/Clang: Uses the __uint128_t extension.
     * - Other platforms: Uses a portable 32-bit decomposition method.
     *
     * @param a First 64-bit unsigned integer.
     * @param b Second 64-bit unsigned integer.
     *
     * @return The full 128-bit multiplication result.
     */
    [[nodiscard]]
    TLX_HD
    inline uint128 mul128(const std::uint64_t a, const std::uint64_t b) noexcept {
        #if defined(__CUDA_ARCH__)
            return (a * b, __umul64hi(a, b));
        #elif defined(_MSC_VER) && defined(_M_X64) //#if defined(__CUDA_ARCH__)
            uint128 output{};
            output.lo = _umul128(a, b, &output.hi);
            return output;
        #elif defined(__SIZEOF_INT128__) //#elif defined(_MSC_VER) && defined(_M_X64)
            const __uint128_t product =
            static_cast<__uint128_t>(a) * b;

            return {
                static_cast<std::uint64_t>(product),
                static_cast<std::uint64_t>(product >> 64)
            };
        #else //#elif defined(__SIZEOF_INT128__)
            const std::uint64_t a0 = static_cast<std::uint32_t>(a);
            const std::uint64_t a1 = a >> 32;
            const std::uint64_t b0 = static_cast<std::uint32_t>(b);
            const std::uint64_t b1 = b >> 32;

            const std::uint64_t p00 = a0 * b0;
            const std::uint64_t p01 = a0 * b1;
            const std::uint64_t p10 = a1 * b0;
            const std::uint64_t p11 = a1 * b1;

            const std::uint64_t middle =
                (p00 >> 32) +
                static_cast<std::uint32_t>(p01) +
                static_cast<std::uint32_t>(p10);

            return {
                (middle << 32) | static_cast<std::uint32_t>(p00),
                p11 + (p01 >> 32) + (p10 >> 32) + (middle >> 32)
            };
        #endif //#elif defined(__SIZEOF_INT128__) #else
    };

    /**
     * @brief Performs a 64-bit mixing operation using a 128-bit multiplication.
     *
     * Multiplies two 64-bit unsigned integers and combines the lower
     * and upper halves of the resulting 128-bit product using XOR.
     *
     * This operation provides an efficient way to distribute input
     * bits across the resulting 64-bit value.
     *
     * @param a First 64-bit input value.
     * @param b Second 64-bit input value.
     *
     * @return A mixed 64-bit unsigned integer.
     */
    [[nodiscard]]
    TLX_HD
    inline std::uint64_t wymix(const std::uint64_t a, const std::uint64_t b) noexcept {
        const uint128 product = mul128(a, b);
        return product.lo ^ product.hi;
    }

    /**
     * @brief Computes a 64-bit hash value using the Wyhash mixing algorithm.
     *
     * Applies secret constants to both input values before performing
     * a 128-bit multiplication. The resulting product is then mixed
     * again to generate the final 64-bit hash value.
     *
     * The secret constants introduce additional bit mixing and help
     * distribute different input values across the output space.
     *
     * @param a First 64-bit input value.
     * @param b Second 64-bit input value.
     *
     * @return A 64-bit hash value.
     */
    [[nodiscard]]
    TLX_HD
    inline std::uint64_t wyhash64(const std::uint64_t a, const std::uint64_t b) noexcept{
        constexpr std::uint64_t secret0 = 0x2d358dccaa6c78a5ull;
        constexpr std::uint64_t secret1 = 0x8bb84b93962eacc9ull;

        const uint128 product = mul128(
            a ^ secret0,
            b ^ secret1
        );

        return wymix(
            product.lo ^ secret0,
            product.hi ^ secret1
        );
    }
} //namespace tlx

#endif //TLX_DETAIL_RANDOM_HPP