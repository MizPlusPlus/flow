#pragma once
#include <vector>

namespace flow
{
template <class T>
class CircularArray
{
public:
  CircularArray(size_t capacity)
  {
    if (capacity < 1)
      capacity = 1;
    v_.reserve(capacity);
  }

  CircularArray(const CircularArray& other) { *this = other; }

  CircularArray& operator=(const CircularArray& other)
  {
    head_ = other.head_;
    v_ = other.v_;
    return *this;
  }

  bool operator==(const CircularArray& other) const
  {
    if (size() != other.size())
      return false;

    for (size_t i = 0; i < size(); ++i)
    {
      if (!((*this)[i] == other[i]))
        return false;
    }

    return true;
  }

  bool operator!=(const CircularArray& other) const { return !(*this == other); }

  size_t size() const { return v_.size(); }
  bool empty() const { return (size() == 0); }
  bool full() const { return (size() == v_.capacity()); }

  void clear()
  {
    head_ = 0;
    v_.clear();
  }

  void push_back(const T& t)
  {
    if (empty())
    {
      // add initial item
      head_ = 0;
      v_.push_back(t);
    }
    else if (full())
    {
      // replace oldest item
      v_[head_] = t;
      head_ = ((head_ + 1) % size());
    }
    else
    {
      // add new item
      v_.push_back(t);
    }
  }

  T& operator[](size_t index) { return v_[(head_ + index) % size()]; }

  const T& operator[](size_t index) const { return v_[(head_ + index) % size()]; }

private:
  CircularArray() = delete;

  std::vector<T> v_;
  size_t head_ = 0;
};
}  // namespace flow
