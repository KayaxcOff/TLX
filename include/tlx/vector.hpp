//
// Created by muham on 1.08.2026.
//

#ifndef TLX_VECTOR_HPP
#define TLX_VECTOR_HPP

#include <tlx/_detail/error.hpp>
#include <tlx/macros.hpp>
#include <tlx/memory.hpp>
#include <tlx/utility.hpp>
#include <initializer_list>

namespace tlx {
    template<typename T, std::size_t N>
    class vec {
        static_assert(N > 0, "Vector's capacity must be positive");
    public:
        TLX_HD
        vec() = default;
        TLX_HD
        constexpr explicit vec(const std::size_t size) {
            if (size > N) {
                exitIf("Vector's size too large");
            }
            for (std::size_t i = 0; i < size; i++) {
                ::tlx::construct(data() + i);
            }
            this->m_size = size;
        }
        TLX_HD
        constexpr vec(std::initializer_list<T> list) {
            if (list.size() > N) {
                exitIf("Vector's size too large");
            }
            std::size_t i = 0;
            for (const T& item : list) {
                ::tlx::construct(data() + i, item);
                ++i;
            }
            this->m_size = i;
        }
        TLX_HD
        constexpr vec(const T* ndata, const std::size_t size) {
            if (size > N) {
                exitIf("Vector's size too large");
            }
            for (std::size_t i = 0; i < size; ++i) {
                ::tlx::construct(data() + i, ndata[i]);
            }
            m_size = size;
        }
        vec(const vec&) requires std::is_trivially_copyable_v<T> = default;
        vec(vec&&) noexcept requires std::is_trivially_copyable_v<T> = default;
        ~vec() requires std::is_trivially_destructible_v<T> = default;

        TLX_HD
        constexpr vec(const vec& other) requires (!std::is_trivially_copyable_v<T>) {
            for (std::size_t i = 0; i < other.m_size; ++i) {
                ::tlx::construct(data() + i, other.data()[i]);
            }
            this->m_size = other.m_size;
        }
        TLX_HD
        constexpr vec(vec&& other) noexcept requires (!std::is_trivially_copyable_v<T>) {
            for (std::size_t i = 0; i < other.m_size; ++i) {
                ::tlx::construct(data() + i, ::tlx::move(other.data()[i]));
                ::tlx::destroy(other.data() + i);
            }
            this->m_size = other.m_size;
            other.m_size = 0;
        }
        TLX_HD
        ~vec() {
            clear();
        }

        TLX_HD
        [[nodiscard]]
        static constexpr std::size_t capacity() noexcept {
            return N;
        }

        TLX_HD
        [[nodiscard]]
        constexpr T* data() noexcept {
            return reinterpret_cast<T*>(this->m_data);
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T* data() const noexcept {
            return reinterpret_cast<const T*>(this->m_data);
        }

        TLX_HD
        [[nodiscard]]
        constexpr std::size_t size() const noexcept {
            return this->m_size;
        }

        TLX_HD
        [[nodiscard]]
        constexpr bool empty() const noexcept {
            return this->m_size == 0;
        }

        TLX_HD
        void push(const T& item) noexcept {
            if (this->m_size >= N) {
                exitIf("Vector's size too large");
            }
            ::tlx::construct(data() + this->m_size, item);
            ++this->m_size;
        }
        TLX_HD
        void push(T&& item) noexcept {
            if (this->m_size >= N) {
                exitIf("Vector's size too large");
            }
            ::tlx::construct(data() + this->m_size, ::tlx::move(item));
            ++this->m_size;
        }
        TLX_HD
        void pop() noexcept {
            if (this->m_size == 0) {
                exitIf("Vector's size is zero");
            }
            --this->m_size;
            ::tlx::destroy(data() + this->m_size);
        }
        TLX_HD
        void resize(const std::size_t new_size) noexcept {
            if (new_size > N) {
                exitIf("New size too large");
            }
            if (new_size < this->m_size) {
                for (std::size_t i = new_size; i < this->m_size; ++i) {
                    ::tlx::destroy(data() + i);
                }
            } else {
                for (std::size_t i = this->m_size; i < new_size; ++i) {
                    ::tlx::construct(data() + i);
                }
            }
            this->m_size = new_size;
        }
        TLX_HD
        void resize(const std::size_t new_size, const T& item) noexcept {
            if (new_size > N) {
                exitIf("New size too large");
            }
            if (new_size < this->m_size) {
                for (std::size_t i = new_size; i < this->m_size; ++i) {
                    ::tlx::destroy(data() + i);
                }
            } else {
                for (std::size_t i = this->m_size; i < new_size; ++i) {
                    ::tlx::construct(data() + i, item);
                }
            }
            this->m_size = new_size;
        }
        TLX_HD
        void assign(std::initializer_list<T> list) {
            if (list.size() > N) {
                exitIf("New size is higher than capacity");
            }
            clear();
            std::size_t i = 0;
            for (const auto& item : list) {
                ::tlx::construct(data() + i++, item);
            }
            this->m_size = list.size();
        }
        TLX_HD
        void assign(const std::size_t count, const T& value) {
            if (count > N) {
                exitIf("New size is higher than capacity");
            }
            clear();
            for (std::size_t i = 0; i < count; ++i) ::tlx::construct(data() + i, value);
            this->m_size = count;
        }
        TLX_HD
        void clear() noexcept {
            for (std::size_t i = 0; i < this->m_size; ++i) {
                ::tlx::destroy(data() + i);
            }
            this->m_size = 0;
        }

        template <typename... Args>
        TLX_HD
        T& emplace(Args&&... args) noexcept {
            if (this->m_size >= N) {
                exitIf("Size is higher than capacity");
            }
            T* p = data() + this->m_size;
            ::tlx::construct(p, ::tlx::forward<Args>(args)...);
            ++m_size;
            return *p;
        }
        TLX_HD
        T* insert(std::size_t index, const T& item) noexcept {
            if (this->m_size >= N) {
                exitIf("Size is higher than capacity");
            }
            if (index > this->m_size) {
                exitIf("Index out of bounds");
            }
            if (index == this->m_size) {
                ::tlx::construct(data() + this->m_size, item);
            } else {
                T tmp(item);
                ::tlx::construct(data() + this->m_size, ::tlx::move(data()[this->m_size - 1]));
                for (std::size_t i = this->m_size - 1; i > index; --i) {
                    data()[i] = ::tlx::move(data()[i - 1]);
                }
                data()[index] = ::tlx::move(tmp);
            }
            ++this->m_size;
            return data() + index;
        }
        TLX_HD T* erase(std::size_t index) {
            if (index >= this->m_size) {
                exitIf("Erase index out of bounds");
            }
            for (std::size_t i = index; i + 1 < this->m_size; ++i) {
                data()[i] = ::tlx::move(data()[i + 1]);
            }
            --this->m_size;
            ::tlx::destroy(data() + this->m_size);
            return data() + index;
        }

        TLX_HD
        [[nodiscard]]
        constexpr T& first() noexcept {
            return data()[0];
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T& first() const noexcept {
            return data()[0];
        }
        TLX_HD
        [[nodiscard]] constexpr T& last() noexcept {
            return data()[this->m_size - 1];
        }
        [[nodiscard]]
        constexpr const T& last() const noexcept {
            return data()[this->m_size - 1];
        }

        TLX_HD
        [[nodiscard]]
        constexpr T* begin() noexcept {
            return data();
        }
        TLX_HD
        [[nodiscard]]
        constexpr T* end() noexcept {
            return data() + this->m_size;
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T* begin() const noexcept {
            return data();
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T* end() const noexcept {
            return data() + this->m_size;
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T* cbegin() const noexcept {
            return data();
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T* cend() const noexcept {
            return data() + this->m_size;
        }

        [[nodiscard]]
        constexpr T& operator[](std::size_t index) noexcept {
            if (index >= this->m_size) {
                exitIf("Index out of bounds");
            }
            return data()[index];
        }
        TLX_HD
        [[nodiscard]]
        constexpr const T& operator[](std::size_t index) const noexcept {
            if (index >= this->m_size) {
                exitIf("Index out of bounds");
            }
            return data()[index];
        }

        TLX_HD
        bool operator==(const vec & other) const {
            if (this->m_size != other.m_size) {
                return false;
            }
            for (std::size_t i = 0; i < this->m_size; ++i) {
                if (data()[i] != other.data()[i]) {
                    return false;
                }
            }
            return true;
        }
        TLX_HD
        bool operator!=(const vec & other) const {
            return !(*this == other);
        }

        vec& operator=(const vec&) requires std::is_trivially_copyable_v<T> = default;
        vec& operator=(vec&&) noexcept requires std::is_trivially_copyable_v<T> = default;

        TLX_HD
        vec& operator=(const vec& other) {
            if (this != &other) {
                clear();
                for (std::size_t i = 0; i < other.m_size; ++i) {
                    ::tlx::construct(data() + i, other.data()[i]);
                }
                this->m_size = other.m_size;
            }
            return *this;
        }
        TLX_HD
        vec& operator=(vec&& other) noexcept {
            if (this != &other) {
                clear();

                for (std::size_t i = 0; i < other.m_size; ++i) {
                    ::tlx::construct(data() + i, ::tlx::move(other.data()[i]));
                    ::tlx::destroy(other.data() + i);
                }

                this->m_size = other.m_size;
                other.m_size = 0;
            }

            return *this;
        }
    private:
        alignas(T) std::byte m_data[N * sizeof(T)]{};
        std::size_t m_size = 0;
    };
} //namespace tlx

#endif //TLX_VECTOR_HPP