#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cassert>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>


template <typename T>
class Array final {
    template<bool IsConst>
    class BasicIterator {
        using Owner = typename std::conditional<IsConst, const Array, Array>::type; //???? Это итератор, надо понять нормально ли его так писать

    public:
        const T& get() const {
            return (*owner_)[index_];
        }

        template<bool Enabled = !IsConst>
        typename std::enable_if<Enabled && !IsConst>::type set(const T& value) {
            (*owner_)[index_] = value;
        }

        void next() {
            index_ += step_;
        }

        bool hasNext() const {
            return index_ >= 0 && index_ < owner_ -> size();
        }

    private:
        friend class Array;

        BasicIterator(Owner& owner, int index, int step)
            : owner_(&owner), index_(index), step_(step) {}

        Owner* owner_;
        int index_;
        int step_;

    };
public:
    using Iterator = BasicIterator<false>;
    using ConstIterator = BasicIterator<true>;

    Array() : Array(4) {}

    Array(int capacity) : capacity_(capacity) {
        if (capacity < 0) {
            throw std::invalid_argument("Array capacity must be nonnegative");
        }
        data_ = allocate(capacity_, block_);
    }

    ~Array() {
        destroy(0, size_);
        std::free(block_);
    }

    Array(const Array& other) : Array(other.capacity_) {
        for (; size_ < other.size_; ++size_) {
            ::new (data_ + size_) T(other.data_[size_]);
        }
    }

    Array(Array&& other) noexcept {
        swap(other);
    }

    Array& operator=(Array other) {
        swap(other);
        return *this;
    }

    int insert(const T& value) {
        return insert(size_, value);
    }

    int insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);
        T saved(value);
        if (size_ == capacity_) {
            grow();
        }

        int hole = size_;
        try {
            for (; hole > index; --hole) {
                relocate(data_ + hole, data_[hole - 1]);
                data_[hole - 1].~T();
            }
            relocate(data_ + index, saved);
        } catch (...) {
            destroy(hole + 1, size_ + 1);
            size_ = hole;
            throw;
        }

        ++size_;
        return index;
    }

    void remove(int index) {
        assert(index >= 0 && index < size_);
        int hole = index;
        data_[hole].~T();
        try {
            for (;hole < size_ -1; ++hole) {
                relocate(data_ + hole, data_[hole + 1]);
                data_[hole + 1].~T();
            }
        } catch (...) {
            destroy(hole + 1, size_);
            size_ = hole;
            throw;
        }
        --size_;
    }
    const T& operator[](int index) const {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    T& operator[](int index) {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    int size() const { return size_; }

    Iterator iterator() { return Iterator(*this, 0, 1); }
    ConstIterator iterator() const { return ConstIterator(*this, 0); }

    Iterator reverseIterator() { return Iterator(*this, size_ - 1, -1); }
    ConstIterator reverseIterator() const { return ConstIterator(*this, size_ - 1, -1); }

private:
    static T* allocate(int capacity, void*& block) {
        if (capacity == 0) {
            return nullptr;
        }
        const std::size_t padding = alignof(T) - 1;
        const auto count = static_cast<std::size_t>(capacity);
        if (count > (std::numeric_limits<std::size_t>::max() - padding) / sizeof(T)) {
            throw std::bad_alloc();
        }
        const std::size_t bytes = count * sizeof(T);
        std::size_t space = bytes + padding;
        block = std::malloc(space);
        if (!block) {
            throw std::bad_alloc();
        }
        void* aligned = block;
        return static_cast<T*>(std::align(alignof(T), bytes, aligned, space));
    }

    static void relocate(T* destination, T& source) {
        ::new (destination) T(std::move_if_noexcept(source));
    }

    void destroy(int first, int end) noexcept {
        while (end > first) {
            data_[--end].~T();
        }
    }

    void grow() {
        if (capacity_ > std::numeric_limits<int>::max() / 2) {
            throw std::length_error("Array capacity cannot be doubled");
        }
        const int newCapacity = capacity_ == 0 ? 1 : capacity_ * 2;
        Array replacement(newCapacity);
        for (; replacement.size_ < size_; ++replacement.size_) {
            const int index = replacement.size_;
            relocate(replacement.data_ + index, data_[index]);
        }
        swap(replacement);
    }

    void swap(Array& other) noexcept {
        using std::swap;
        swap(block_, other.block_);
        swap(data_, other.data_);
        swap(size_, other.size_);
        swap(capacity_, other.capacity_);
    }

    void* block_ = nullptr;
    T* data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;
};
#endif