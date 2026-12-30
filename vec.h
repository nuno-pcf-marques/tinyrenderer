#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <concepts>
#include <ostream>

template <std::size_t N>
    requires (N > 0)
class vec {
    public:
        constexpr vec() noexcept = default;

        template <typename... Args>
            requires (sizeof...(Args) == N) && (std::convertible_to<Args, double> && ...)
        constexpr vec(Args... args) noexcept : m_array{static_cast<double>(args)...} {}

        constexpr std::size_t size() const noexcept { return N; }

        constexpr double x() const noexcept { return m_array[0]; }
        constexpr double y() const noexcept requires(N > 1) { return m_array[1]; }
        constexpr double z() const noexcept requires(N > 2) { return m_array[2]; }
        constexpr double w() const noexcept requires(N > 3) { return m_array[3]; }

        constexpr double& x() noexcept { return m_array[0]; }
        constexpr double& y() noexcept requires(N > 1) { return m_array[1]; }
        constexpr double& z() noexcept requires(N > 2) { return m_array[2]; }
        constexpr double& w() noexcept requires(N > 3) { return m_array[3]; }

        constexpr double operator[](std::size_t i) const noexcept {
            return m_array[i];
        }

        constexpr double& operator[](std::size_t i) noexcept {
            return m_array[i];
        }

        constexpr vec& operator+=(const vec& u) noexcept {
            for (std::size_t i = 0; i < N; i++) {
                m_array[i] += u[i];
            }
            return *this;
        }

        constexpr vec& operator-=(const vec& u) noexcept {
            for (std::size_t i = 0; i < N; i++) {
                m_array[i] -= u[i];
            }
            return *this;
        }

        constexpr vec& operator*=(double t) noexcept {
            for (std::size_t i = 0; i < N; i++) {
                m_array[i] *= t;
            }
            return *this;
        }

        constexpr vec& operator/=(double t) noexcept {
            return *this *= (1 / t);
        }

        constexpr double length_squared() const noexcept {
            double sum{0.0};
            for (std::size_t i = 0; i < N; i++) {
                sum += m_array[i] * m_array[i];
            }
            return sum;
        }

        double length() const noexcept {
            return std::sqrt(length_squared());
        }

        vec& normalize() noexcept {
            *this /= length();
            return *this;
        }

        constexpr auto begin() noexcept { return m_array.begin(); }
        constexpr auto end() noexcept { return m_array.end(); }
        constexpr auto begin() const noexcept { return m_array.begin(); }
        constexpr auto end() const noexcept { return m_array.end(); }

        friend constexpr vec operator+(vec u, const vec& v) noexcept { return u += v; }
        friend constexpr vec operator-(vec u, const vec& v) noexcept { return u -= v; }
        friend constexpr vec operator-(vec u) noexcept { return u *= -1.0; }
        friend constexpr vec operator*(vec u, double t) noexcept { return u *= t; }
        friend constexpr vec operator*(double t, vec u) noexcept { return u *= t; }
        friend constexpr vec operator/(vec u, double t) noexcept { return u /= t; }

        friend constexpr bool operator==(const vec&, const vec&) = default;

        friend std::ostream& operator<<(std::ostream& os, const vec<N>& u) {
            os << '(';
            const char* sep = "";
            for (const auto& x : u) {
                os << sep << x;
                sep = ", ";
            }
            return os << ')';
        }
        
    private:
        std::array<double, N> m_array {};
};

using vec2 = vec<2>;
using vec3 = vec<3>;
using vec4 = vec<4>;

template<std::size_t N>
constexpr double dot(const vec<N>& u, const vec<N>& v) noexcept {
    double sum{};
    for (std::size_t i = 0; i < N; i++) { sum += u[i] * v[i]; }
    return sum;
}

template<std::size_t N>
vec<N> unit_vector(vec<N> u) {
    return u.normalize();
}

constexpr vec<3> cross(const vec<3>&u, const vec<3>& v) noexcept {
    return vec<3>(u.y() * v.z() - u.z() * v.y(), u.z() * v.x() - u.x() * v.z(), u.x() * v.y() - u.y() * v.x());
}