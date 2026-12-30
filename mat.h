#pragma once

#include "vec.h"
#include <concepts>
#include <cstddef>
#include "common.h"

// M is number of rows, N is number of columns
// Each vector is a row vector with N elements
template <std::size_t M, std::size_t N>
    requires((N > 0) && (M > 0))
class mat {
    public:
        constexpr mat() noexcept = default;
        template<typename ...Args>
            requires(sizeof...(Args) == M) && (std::convertible_to<Args, vec<N>> && ...)
        constexpr mat(Args... args) noexcept : m_array{static_cast<vec<N>>(args)...} {}

        static constexpr mat identity() requires (M == N) {
            mat m{};
            for (std::size_t i = 0; i < N; ++i)
                m[i][i] = 1;
            return m;
        }

        constexpr vec<N>& operator[](std::size_t i) noexcept { return m_array[i]; }
        constexpr const vec<N>& operator[](std::size_t i) const noexcept { return m_array[i]; }

        constexpr vec<N> row(std::size_t i) const noexcept { return (*this)[i]; }
        constexpr vec<M> col(std::size_t j) const noexcept {
            vec<M> v{};
            for (std::size_t i = 0; i < M; i++) {
                v[i] = (*this)[i][j];
            }

            return v;
        }

        friend std::ostream& operator<<(std::ostream& os, const mat<M, N>& m) {
            for (std::size_t i = 0; i < M; i++) {
                os << m[i] << "\n";
            }
        
            return os;
        }

        friend constexpr vec<M> operator*(const mat& m, const vec<N>& v) noexcept {
            vec<M> u{};
        
            for (std::size_t i = 0; i < M; i++) {
                u[i] = dot(m[i], v);
            }
            
            return u;
        }
        
    private:
        std::array<vec<N>, M> m_array {};
};

using mat2 = mat<2,2>;
using mat3 = mat<3,3>;
using mat4 = mat<4,4>;

template <std::size_t M, std::size_t N, std::size_t K>
constexpr mat<M, N> operator*(const mat<M, K>& m1, const mat<K, N>& m2) noexcept {
    mat<M, N> m{};

    for (std::size_t i = 0; i < M; i++) {
        for (std::size_t j = 0; j < N; j++) {
            m[i][j] = dot(m1[i], m2.col(j));
        }
    }

    return m;
}

template <std::size_t M, std::size_t N>
constexpr mat<N, M> transpose(const mat<M, N>& m) noexcept {
    mat<N, M> transpose{};

    // maybe this can be better I dont care
    for (std::size_t i = 0; i < M; i++) {
        for (std::size_t j = 0; j < N; j++) {
            transpose[j][i] = m[i][j];
        }
    }

    return transpose;
}

template <std::size_t M, std::size_t N>
constexpr mat<M-1, N-1> minor_mat(const mat<M, N>& m, std::size_t i, std::size_t j) noexcept requires(M > 1) {
    mat<M-1, N-1> minor{};
    
    for (std::size_t k = 0; k < M; k++) {
        if (k != i) {
            for (std::size_t l = 0; l < N; l++) {
                if (l != j) {
                    minor[k > i ? k - 1 : k][l > j ? l - 1 : l] = m[k][l];
                }
            }
        }
    }

    return minor;
}

template <std::size_t M>
constexpr double determinant(const mat<M, M>& m) noexcept {
    if constexpr (M == 1)
        return m[0][0];
    else if constexpr (M == 2)
        return (m[0][0] * m[1][1]) - (m[0][1] * m[1][0]);
    else {
        auto det = 0.0;
        for (std::size_t j = 0; j < M; j++) {
            det += m[0][j] * cofactor(m, 0, j); 
        }
        return det;
    }
}

template <std::size_t M>
constexpr double cofactor(const mat<M, M>& m, std::size_t i, std::size_t j) noexcept requires(M > 1) {
    return ((j + i) % 2 == 0 ? 1.0 : -1.0) * determinant(minor_mat(m, i, j));
}

template <std::size_t M>
constexpr mat<M, M> inverse(const mat<M, M>& m) noexcept {
    mat<M, M> inverse{};
    auto det_m = determinant(m);

    // this needs to be better
    if (det_m == 0.0) {
        return inverse;
    }

    // this cae needs fix.
    if constexpr (M == 1) {
        inverse[0][0] == -1.0;
    } else {
        for (std::size_t i = 0; i < M; i++) {
            for(std::size_t j = 0; j < M; j++) {
                inverse[j][i] = cofactor(m, i, j) / det_m;
            }
        }
    }

    return inverse;
}

constexpr vec<2> rot(const vec<2> &u, double degrees) {
    auto rad_degrees = degree_to_radians(degrees);
    mat<2,2> rot{vec2{cos(rad_degrees), -sin(rad_degrees)}, vec2{sin(rad_degrees), cos(rad_degrees)}};
    return rot * u;
}

constexpr vec<3> rot_x(const vec<3> &u, double degrees) {
    auto rad_degrees = degree_to_radians(degrees);
    mat<3,3> rot{vec3{1, 0, 0}, 
                 vec3{0, cos(rad_degrees), -sin(rad_degrees)}, 
                 vec3{0, sin(rad_degrees), cos(rad_degrees)}};
    return rot * u;
}

constexpr vec<3> rot_y(const vec<3> &u, double degrees) {
    auto rad_degrees = degree_to_radians(degrees);
    mat<3,3> rot{vec3{cos(rad_degrees), 0, sin(rad_degrees)}, 
                 vec3{0, 1, 0}, 
                 vec3{-sin(rad_degrees), 0, cos(rad_degrees)}};
    return rot * u;
}

constexpr vec<3> rot_z(const vec<3> &u, double degrees) {
    auto rad_degrees = degree_to_radians(degrees);
    mat<3,3> rot{vec3{cos(rad_degrees), -sin(rad_degrees), 0}, 
                 vec3{sin(rad_degrees), cos(rad_degrees), 0}, 
                 vec3{0, 0, 1}};
    return rot * u;
}