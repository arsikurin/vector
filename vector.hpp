#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <utility>

namespace custom_vector {

template <class T>
class vector {
public:
  using value_type = T;
  using size_type = std::size_t;

  using reference = value_type &;
  using const_reference = const value_type &;

  using pointer = value_type *;
  using const_pointer = const value_type *;

  using iterator = value_type *;
  using const_iterator = const value_type *;

  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  vector() : data_(nullptr), size_(0), capacity_(0) {}

  explicit vector(const size_type count) : vector() {
    if (count == 0) {
      return;
    }

    data_ = _allocate(count);
    size_type i = 0;
    try {
      while (i < count) {
        std::construct_at(begin() + i++);
      }
    } catch (...) {
      std::destroy(begin(), begin() + i);
      _deallocate(data_);
      throw;
    }
    size_ = capacity_ = count;
  }

  vector(const size_type count, const_reference value) : vector() {
    if (count == 0) {
      return;
    }

    data_ = _allocate(count);
    size_type i = 0;
    try {
      while (i < count) {
        std::construct_at(begin() + i++, value);
      }
    } catch (...) {
      std::destroy(begin(), begin() + i);
      _deallocate(data_);
      throw;
    }
    size_ = capacity_ = count;
  }

  template <std::input_iterator It>
  vector(It first, It last) : vector() {
    while (first != last) {
      emplace_back(*first++);
    }
  }

  vector(std::initializer_list<value_type> init)
      : vector(init.begin(), init.end()) {}

  vector(const vector &other) : vector(other.begin(), other.end()) {}

  vector(vector &&other) noexcept
      : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }

  ~vector() {
    std::destroy(begin(), end());
    _deallocate(data_);
  }

  vector &operator=(const vector &other) {
    if (this == &other) {
      return *this;
    }

    assign(other.begin(), other.end());

    return *this;
  }

  vector &operator=(vector &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    clear();
    _deallocate(data_);
    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;

    return *this;
  }

  vector &operator=(std::initializer_list<value_type> ilist) {
    assign(ilist.begin(), ilist.end());

    return *this;
  }

  void assign(const size_type count, const_reference value) {
    if (count <= capacity_) {
      std::fill_n(data_, std::min(count, size_), value);
      if (size_ < count) {
        for (size_type i = count; i < count; ++i) {
          std::construct_at(data_ + i, value);
        }
      } else {
        std::destroy(data_ + count, data_ + size_);
      }
      size_ = count;

      return;
    }

    vector tmp(count, value);
    swap(tmp);
  }

  template <std::input_iterator It>
  void assign(It first, It last) {
    clear();
    while (first != last) {
      emplace_back(*first++);
    }
  }

  void assign(std::initializer_list<value_type> ilist) {
    assign(ilist.begin(), ilist.end());
  }

  reference at(const size_type idx) {
    if (idx >= size_) {
      throw std::out_of_range("at out of range");
    }

    return data_[idx];
  }
  const_reference at(const size_type idx) const {
    if (idx >= size_) {
      throw std::out_of_range("at out of range");
    }

    return data_[idx];
  }

  reference operator[](const size_type idx) { return data_[idx]; }
  const_reference operator[](const size_type idx) const { return data_[idx]; }

  reference front() { return data_[0]; }
  const_reference front() const { return data_[0]; }

  reference back() { return data_[size_ - 1]; }
  const_reference back() const { return data_[size_ - 1]; }

  pointer data() { return data_; }
  const_pointer data() const { return data_; }

  iterator begin() { return data_; }
  const_iterator begin() const { return data_; }
  const_iterator cbegin() const { return data_; }

  iterator end() { return data_ + size_; }
  const_iterator end() const { return data_ + size_; }
  const_iterator cend() const { return data_ + size_; }

  reverse_iterator rbegin() { return reverse_iterator(end()); }
  const_reverse_iterator rbegin() const {
    return const_reverse_iterator(end());
  }
  const_reverse_iterator crbegin() const {
    return const_reverse_iterator(end());
  }

  reverse_iterator rend() { return reverse_iterator(begin()); }
  const_reverse_iterator rend() const {
    return const_reverse_iterator(begin());
  }
  const_reverse_iterator crend() const {
    return const_reverse_iterator(begin());
  }

  bool empty() const { return size_ == 0; }
  size_type size() const { return size_; }

  void reserve(const size_type capacity) {
    if (capacity <= capacity_) {
      return;
    }

    _reallocate(capacity);
  }

  size_type capacity() const { return capacity_; }

  void clear() {
    std::destroy(begin(), end());
    size_ = 0;
  }

  iterator erase(const_iterator pos) {
    if (pos < cbegin() || pos >= cend()) {
      throw std::out_of_range("erase out of range");
    }

    auto idx = static_cast<size_type>(pos - cbegin());
    for (size_type i = idx; i + 1 < size_; ++i) {
      data_[i] = std::move(data_[i + 1]);
    }
    std::destroy(end() - 1, end());
    --size_;

    return begin() + idx;
  }

  iterator erase(const_iterator first, const_iterator last) {
    if (first < cbegin() || last > cend() || first > last) {
      throw std::out_of_range("erase out of range");
    }

    auto idx = static_cast<size_type>(first - cbegin());
    auto eidx = static_cast<size_type>(last - cbegin());
    size_type count = eidx - idx;
    for (size_type i = idx; i + count < size_; ++i) {
      data_[i] = std::move(data_[i + count]);
    }
    std::destroy(end() - count, end());
    size_ -= count;

    return begin() + idx;
  }

  template <class... Args>
  reference emplace_back(Args &&...args) {
    if (size_ == capacity_) {
      _reallocate(size_ + 1);
    }

    std::construct_at(end(), std::forward<Args>(args)...);
    ++size_;

    return back();
  }

  void push_back(const_reference value) { emplace_back(value); }
  void push_back(value_type &&value) { emplace_back(std::move(value)); }

  void pop_back() {
    if (size_ == 0) {
      throw std::out_of_range("pop_back on empty vector");
    }

    std::destroy(end() - 1, end());
    --size_;
  }

  void resize(const size_type count) {
    if (count < size_) {
      std::destroy(begin() + count, end());
      size_ = count;
    } else if (count > size_) {
      if (count > capacity_) {
        _reallocate(count);
      }

      size_type i = size_;
      try {
        while (i < count) {
          std::construct_at(begin() + i++);
        }
      } catch (...) {
        std::destroy(end(), begin() + i);
        throw;
      }
      size_ = count;
    }
  }

  void resize(const size_type count, const_reference value) {
    if (count < size_) {
      std::destroy(begin() + count, end());
      size_ = count;
    } else if (count > size_) {
      if (count > capacity_) {
        _reallocate(count);
      }

      size_type i = size_;
      try {
        while (i < count) {
          std::construct_at(begin() + i++, value);
        }
      } catch (...) {
        std::destroy(end(), begin() + i);
        throw;
      }
      size_ = count;
    }
  }

  void swap(vector &other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
  }

private:
  pointer data_;
  size_type size_;
  size_type capacity_;

  pointer _allocate(const size_type count) {
    if (!count) {
      return nullptr;
    }

    return static_cast<pointer>(::operator new(sizeof(value_type) * count));
  }
  void _deallocate(pointer ptr) {
    if (ptr) {
      ::operator delete(static_cast<void *>(ptr));
    }
  }

  void _reallocate(size_type new_capacity) {
    new_capacity = std::max(capacity_ ? capacity_ * 2 : 1, new_capacity);
    pointer new_data = _allocate(new_capacity);

    size_type i = 0;
    try {
      while (i < size_) {
        std::construct_at(new_data + i, std::move_if_noexcept(data_[i]));
        ++i;
      }
    } catch (...) {
      std::destroy(new_data, new_data + i);
      _deallocate(new_data);
      throw;
    }

    std::destroy(begin(), end());
    _deallocate(data_);
    data_ = new_data;
    capacity_ = new_capacity;
  }
};

} // namespace custom_vector
