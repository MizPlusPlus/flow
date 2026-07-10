#include "flow_number.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
std::size_t NumberSequenceHasher::operator()(const NumberSequence& number_sequence) const
{
  const NumberSequence::SEQ& seq = number_sequence.GetList();

  size_t result = 0;
  for (size_t i = 0; i < seq.size(); i++)
    hash_combine(result, seq[i]);

  return result;
}

NumberSequence::NumberSequence(int64_t a)
{
  seq_.resize(1);
  seq_[0] = a;
}

NumberSequence::NumberSequence(int64_t a, int64_t b)
{
  seq_.resize(2);
  seq_[0] = a;
  seq_[1] = b;
}

NumberSequence::NumberSequence(int64_t a, int64_t b, int64_t c)
{
  seq_.resize(3);
  seq_[0] = a;
  seq_[1] = b;
  seq_[2] = c;
}

NumberSequence::NumberSequence(const SEQ& seq)
{
  SetList(seq);
}

NumberSequence::NumberSequence(const QString& str)
{
  FromString(str);
}

bool NumberSequence::IsEmptyOrZero() const
{
  for (size_t i = 0; i < seq_.size(); i++)
  {
    if (seq_[i] != 0)
      return false;
  }

  return true;
}

void NumberSequence::Clear()
{
  seq_.clear();
}

bool NumberSequence::operator==(const NumberSequence& other) const
{
  return (seq_ == other.seq_);
}

bool NumberSequence::operator!=(const NumberSequence& other) const
{
  return (seq_ != other.seq_);
}

bool NumberSequence::operator>(const NumberSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());

  for (size_t i = 0; i < max_size; i++)
  {
    int64_t value = Get(i, 0);
    int64_t other_value = other.Get(i, 0);
    if (value != other_value)
      return (value > other_value);
  }

  return false;
}

bool NumberSequence::operator<(const NumberSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());

  for (size_t i = 0; i < max_size; i++)
  {
    int64_t value = Get(i, 0);
    int64_t other_value = other.Get(i, 0);
    if (value != other_value)
      return (value < other_value);
  }

  return false;
}

bool NumberSequence::operator>=(const NumberSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());
  if (max_size == 0)
    return true;

  size_t last_index = (max_size - 1);
  for (size_t i = 0; i < last_index; i++)
  {
    int64_t value = Get(i, 0);
    int64_t other_value = other.Get(i, 0);
    if (value != other_value)
      return (value > other_value);
  }

  return (Get(last_index, 0) >= other.Get(last_index, 0));
}

bool NumberSequence::operator<=(const NumberSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());
  if (max_size == 0)
    return true;

  size_t last_index = (max_size - 1);
  for (size_t i = 0; i < last_index; i++)
  {
    int64_t value = Get(i, 0);
    int64_t other_value = other.Get(i, 0);
    if (value != other_value)
      return (value < other_value);
  }

  return (Get(last_index, 0) <= other.Get(last_index, 0));
}

int64_t NumberSequence::Get(size_t index, int64_t default_value /* =-1 */) const
{
  if (index >= seq_.size())
    return default_value;

  return seq_[index];
}

bool NumberSequence::TryGet(size_t index, int64_t& value) const
{
  if (index >= seq_.size())
    return false;

  value = seq_[index];
  return true;
}

void NumberSequence::Set(size_t index, int64_t value)
{
  if (seq_.size() <= index)
    seq_.resize(index + 1);

  seq_[index] = value;
}

void NumberSequence::SetList(const SEQ& seq)
{
  seq_ = seq;
}

QString NumberSequence::ToString() const
{
  QString str;

  for (size_t i = 0; i < seq_.size(); i++)
  {
    if (i != 0)
      str.append(QLatin1Char('.'));
    str.append(QString::number(seq_[i]));
  }

  return str;
}

void NumberSequence::FromString(const QString& str)
{
  Clear();

  QStringList parts = str.split(QLatin1Char('.'), EtcQtKeepEmptyParts);
  if (parts.size() < 1)
    return;

  seq_.reserve(static_cast<size_t>(parts.size()));
  bool ok = false;
  for (int i = 0; i < parts.size(); i++)
  {
    int64_t n = static_cast<int64_t>(parts[i].toLongLong(&ok));
    if (ok)
      seq_.push_back(n);
  }
}

std::size_t DecimalNumberHasher::operator()(const DecimalNumber& decimal_number) const
{
  size_t result = 0;
  hash_combine(result, decimal_number.leadingZerosConst(), decimal_number.constValue());
  return result;
}

DecimalNumber::DecimalNumber(int64_t value /*=0*/, uint8_t leading_zeros /*= 0*/)
  : leading_zeros_(leading_zeros)
  , value_(value)
{
}

DecimalNumber::DecimalNumber(const QString& str)
{
  FromString(str);
}

bool DecimalNumber::operator==(const DecimalNumber& other) const
{
  return (leading_zeros_ == other.leading_zeros_ && value_ == other.value_);
}

bool DecimalNumber::operator!=(const DecimalNumber& other) const
{
  return !((*this) == other);
}

bool DecimalNumber::operator>(const DecimalNumber& other) const
{
  if (value_ != 0 && other.value_ != 0 && (value_ < 0) == (other.value_ < 0) && leading_zeros_ != other.leading_zeros_)
  {
    if (value_ < 0)
      return (leading_zeros_ > other.leading_zeros_);
    else
      return (leading_zeros_ < other.leading_zeros_);
  }

  return (value_ > other.value_);
}

bool DecimalNumber::operator<(const DecimalNumber& other) const
{
  if (value_ != 0 && other.value_ != 0 && (value_ < 0) == (other.value_ < 0) && leading_zeros_ != other.leading_zeros_)
  {
    if (value_ < 0)
      return (leading_zeros_ < other.leading_zeros_);
    else
      return (leading_zeros_ > other.leading_zeros_);
  }

  return (value_ < other.value_);
}

bool DecimalNumber::operator>=(const DecimalNumber& other) const
{
  if (value_ != 0 && other.value_ != 0 && (value_ < 0) == (other.value_ < 0) && leading_zeros_ != other.leading_zeros_)
  {
    if (value_ < 0)
      return (leading_zeros_ > other.leading_zeros_);
    else
      return (leading_zeros_ < other.leading_zeros_);
  }

  return (value_ >= other.value_);
}

bool DecimalNumber::operator<=(const DecimalNumber& other) const
{
  if (value_ != 0 && other.value_ != 0 && (value_ < 0) == (other.value_ < 0) && leading_zeros_ != other.leading_zeros_)
  {
    if (value_ < 0)
      return (leading_zeros_ < other.leading_zeros_);
    else
      return (leading_zeros_ > other.leading_zeros_);
  }

  return (value_ <= other.value_);
}

QString DecimalNumber::ToString() const
{
  QString str;
  if (value_ == 0)
    return QLatin1String("0");

  if (value_ < 0)
    str += QLatin1Char('-');

  str += QString(static_cast<int>(leading_zeros_), QLatin1Char('0'));
  str += QString::number(qAbs(value_));

  return str;
}

bool DecimalNumber::FromString(const QString& str)
{
  bool ok = false;
  qlonglong val = str.toLongLong(&ok);
  if (!ok)
    return false;

  value_ = static_cast<int64_t>(val);
  leading_zeros_ = uint8_t(0);
  if (value_ == 0)
    return true;

  for (int i = 0; i < str.size(); ++i)
  {
    QChar c = str[i];
    if (c == QLatin1Char('0'))
      ++leading_zeros_;
    else if (c.isDigit())
      break;
  }

  return true;
}

std::size_t DecimalSequenceHasher::operator()(const DecimalSequence& decimal_sequence) const
{
  const DecimalSequence::SEQ& seq = decimal_sequence.GetList();

  size_t result = 0;
  for (size_t i = 0; i < seq.size(); i++)
    hash_combine(result, DecimalNumberHasher()(seq[i]));

  return result;
}

DecimalSequence::DecimalSequence(const DecimalNumber& a)
{
  seq_.resize(1);
  seq_[0] = a;
}

DecimalSequence::DecimalSequence(const DecimalNumber& a, const DecimalNumber& b)
{
  seq_.resize(2);
  seq_[0] = a;
  seq_[1] = b;
}

DecimalSequence::DecimalSequence(const DecimalNumber& a, const DecimalNumber& b, const DecimalNumber& c)
{
  seq_.resize(3);
  seq_[0] = a;
  seq_[1] = b;
  seq_[2] = c;
}

DecimalSequence::DecimalSequence(const SEQ& seq)
{
  SetList(seq);
}

DecimalSequence::DecimalSequence(const QString& str)
{
  FromString(str);
}

bool DecimalSequence::IsEmptyOrZero() const
{
  for (size_t i = 0; i < seq_.size(); i++)
  {
    if (seq_[i] != DecimalNumber(0))
      return false;
  }

  return true;
}

void DecimalSequence::Clear()
{
  seq_.clear();
}

bool DecimalSequence::operator==(const DecimalSequence& other) const
{
  return (seq_ == other.seq_);
}

bool DecimalSequence::operator!=(const DecimalSequence& other) const
{
  return (seq_ != other.seq_);
}

bool DecimalSequence::operator>(const DecimalSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());

  for (size_t i = 0; i < max_size; i++)
  {
    const DecimalNumber& value = Get(i);
    const DecimalNumber& other_value = other.Get(i);
    if (value != other_value)
      return (value > other_value);
  }

  return false;
}

bool DecimalSequence::operator<(const DecimalSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());

  for (size_t i = 0; i < max_size; i++)
  {
    const DecimalNumber& value = Get(i);
    const DecimalNumber& other_value = other.Get(i);
    if (value != other_value)
      return (value < other_value);
  }

  return false;
}

bool DecimalSequence::operator>=(const DecimalSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());
  if (max_size == 0)
    return true;

  size_t last_index = (max_size - 1);
  for (size_t i = 0; i < last_index; i++)
  {
    const DecimalNumber& value = Get(i);
    const DecimalNumber& other_value = other.Get(i);
    if (value != other_value)
      return (value > other_value);
  }

  return (Get(last_index) >= other.Get(last_index));
}

bool DecimalSequence::operator<=(const DecimalSequence& other) const
{
  size_t max_size = qMax(seq_.size(), other.seq_.size());
  if (max_size == 0)
    return true;

  size_t last_index = (max_size - 1);
  for (size_t i = 0; i < last_index; i++)
  {
    const DecimalNumber& value = Get(i);
    const DecimalNumber& other_value = other.Get(i);
    if (value != other_value)
      return (value < other_value);
  }

  return (Get(last_index) <= other.Get(last_index));
}

DecimalNumber DecimalSequence::Get(size_t index, const DecimalNumber& default_value /* =DecimalNumber() */) const
{
  if (index >= seq_.size())
    return default_value;

  return seq_[index];
}

bool DecimalSequence::TryGet(size_t index, DecimalNumber& value) const
{
  if (index >= seq_.size())
    return false;

  value = seq_[index];
  return true;
}

void DecimalSequence::Set(size_t index, const DecimalNumber& value)
{
  if (seq_.size() <= index)
    seq_.resize(index + 1);

  seq_[index] = value;
}

void DecimalSequence::SetList(const SEQ& seq)
{
  seq_ = seq;
}

QString DecimalSequence::ToString() const
{
  QString str;

  for (size_t i = 0; i < seq_.size(); i++)
  {
    if (i != 0)
      str.append(QLatin1Char('.'));
    str.append(seq_[i].ToString());
  }

  return str;
}

void DecimalSequence::FromString(const QString& str)
{
  Clear();

  QStringList parts = str.split(QLatin1Char('.'), EtcQtKeepEmptyParts);
  if (parts.size() < 1)
    return;

  DecimalNumber decimal_number;
  seq_.reserve(static_cast<size_t>(parts.size()));
  for (int i = 0; i < parts.size(); i++)
  {
    if (decimal_number.FromString(parts[i]))
      seq_.push_back(decimal_number);
  }
}

void DecimalSequence::FromFloat(float f, uint8_t decimals)
{
  int64_t whole = static_cast<int64_t>(f);

  int64_t frac = qRound64(qAbs(f - whole) * static_cast<float>(std::pow(10, decimals)));
  if (frac != 0)
  {
    int leadingZeros = qMax(0, static_cast<int>(decimals) - NumDigits(frac));
    *this = DecimalSequence(whole, DecimalNumber(frac, static_cast<uint8_t>(leadingZeros)));
  }
  else
    *this = DecimalSequence(whole);
}

float DecimalSequence::ToFloat() const
{
  float f = static_cast<float>(Get(0).constValue());

  if (seq_.size() > 1)
  {
    const DecimalNumber& frac = seq_[1];
    if (frac.constValue() != 0)
    {
      int p = NumDigits(frac.constValue()) + frac.leadingZerosConst();
      f += frac.constValue() / static_cast<float>(std::pow(10, p));
    }
  }

  return f;
}
}  // namespace flow
