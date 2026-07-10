#pragma once
#include "etc_qt_core.h"

#include <vector>
#include <unordered_set>

namespace flow
{
class NumberSequence
{
public:
  typedef std::vector<int64_t> SEQ;

  NumberSequence() = default;
  explicit NumberSequence(int64_t a);
  NumberSequence(int64_t a, int64_t b);
  NumberSequence(int64_t a, int64_t b, int64_t c);
  NumberSequence(const SEQ& seq);
  explicit NumberSequence(const QString& str);

  bool IsEmpty() const { return seq_.empty(); }
  bool IsEmptyOrZero() const;
  void Clear();
  bool operator==(const NumberSequence& other) const;
  bool operator!=(const NumberSequence& other) const;
  bool operator>(const NumberSequence& other) const;
  bool operator<(const NumberSequence& other) const;
  bool operator>=(const NumberSequence& other) const;
  bool operator<=(const NumberSequence& other) const;
  int64_t Get(size_t index, int64_t default_value = -1) const;
  bool TryGet(size_t index, int64_t& value) const;
  void Set(size_t index, int64_t value);
  const SEQ& GetList() const { return seq_; }
  void SetList(const SEQ& seq);
  QString ToString() const;
  void FromString(const QString& str);

private:
  SEQ seq_;
};

struct NumberSequenceHasher
{
  std::size_t operator()(const NumberSequence& number_sequence) const;
};

// can represent whole numbers after the decimal point, with leading zeros
// ex: 1, 01, 001, 0001
class DecimalNumber
{
public:
  DecimalNumber(int64_t value = 0, uint8_t leading_zeros = 0);
  DecimalNumber(const QString& str);

  bool operator==(const DecimalNumber& other) const;
  bool operator!=(const DecimalNumber& other) const;
  bool operator>(const DecimalNumber& other) const;
  bool operator<(const DecimalNumber& other) const;
  bool operator>=(const DecimalNumber& other) const;
  bool operator<=(const DecimalNumber& other) const;
  int64_t& value() { return value_; }
  const int64_t& constValue() const { return value_; }
  uint8_t& leadingZeros() { return leading_zeros_; }
  const uint8_t& leadingZerosConst() const { return leading_zeros_; }
  QString ToString() const;
  bool FromString(const QString& str);

private:
  uint8_t leading_zeros_ = 0;
  int64_t value_ = 0;
};

struct DecimalNumberHasher
{
  std::size_t operator()(const DecimalNumber& decimal_number) const;
};

class DecimalSequence
{
public:
  typedef std::vector<DecimalNumber> SEQ;

  DecimalSequence() = default;
  explicit DecimalSequence(const DecimalNumber& a);
  DecimalSequence(const DecimalNumber& a, const DecimalNumber& b);
  DecimalSequence(const DecimalNumber& a, const DecimalNumber& b, const DecimalNumber& c);
  DecimalSequence(const SEQ& seq);
  explicit DecimalSequence(const QString& str);

  bool IsEmpty() const { return seq_.empty(); }
  bool IsEmptyOrZero() const;
  void Clear();
  bool operator==(const DecimalSequence& other) const;
  bool operator!=(const DecimalSequence& other) const;
  bool operator>(const DecimalSequence& other) const;
  bool operator<(const DecimalSequence& other) const;
  bool operator>=(const DecimalSequence& other) const;
  bool operator<=(const DecimalSequence& other) const;
  DecimalNumber Get(size_t index, const DecimalNumber& default_value = DecimalNumber()) const;
  bool TryGet(size_t index, DecimalNumber& value) const;
  void Set(size_t index, const DecimalNumber& value);
  const SEQ& GetList() const { return seq_; }
  void SetList(const SEQ& seq);
  QString ToString() const;
  void FromString(const QString& str);
  void FromFloat(float f, uint8_t decimals);
  float ToFloat() const;

private:
  SEQ seq_;
};

struct DecimalSequenceHasher
{
  std::size_t operator()(const DecimalSequence& decimal_sequence) const;
};

typedef std::unordered_set<DecimalSequence, DecimalSequenceHasher> DecimalSequenceSet;
}  // namespace flow
