#include "sfc/core/fmt.h"
#include "sfc/core/num.h"

namespace sfc::fmt {

namespace {

constexpr u32 MAX_PRECISION = 20U;

auto fast_exp10(int n) -> f64 {
  constexpr u32 TBL_LEN = 32U;
  constexpr f64 EXP_TBL[] = {
      1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10,
      1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21,
      1e22, 1e23, 1e24, 1e25, 1e26, 1e27, 1e28, 1e29, 1e30, 1e31,
  };

  auto u = n < 0 ? u32(-n) : u32(n);
  if (u == 0) {
    return 1.0;
  }

  auto x = 1.0;
  for (; u >= TBL_LEN; u -= TBL_LEN) {
    x *= 1e32;
  }
  x *= EXP_TBL[u];

  if (n < 0) {
    x = 1.0 / x;
  }
  return x;
}

auto fast_frexp10(f64 uflt, int* exp) -> f64 {
  auto e2 = 0;
  __builtin_frexp(uflt, &e2);

  auto e10 = int(e2 * 0.301029995663981195);
  auto m10 = uflt / fast_exp10(e10);

  if (m10 >= 10.0) {
    m10 /= 10.0;
    e10 += 1;
  } else if (m10 < 1.0 && m10 != 0.0) {
    m10 *= 10.0;
    e10 -= 1;
  }

  *exp = e10;
  return m10;
}

auto precision_ratio(u32 precision) -> u64 {
  constexpr u64 EXP_10 = u64(1e10);   // 1e10
  constexpr u64 EXP_MAX = u64(1e19);  // 1e19
  constexpr u64 EXP_TBL[10] = {
      1U, 10U, 100U, 1000U, 10000U, 100000U, 1000000U, 10000000U, 100000000U, 1000000000U};

  if (precision < 10) return EXP_TBL[precision];
  if (precision < 20) return EXP_10 * EXP_TBL[precision - 10];
  return EXP_MAX;
}

struct FixFloat {
  u64 _int;  // int part
  u64 _flt;  // flt part

  static auto new_(f64 uflt, u32 precision) -> FixFloat {
    if (precision >= MAX_PRECISION) {
      precision = MAX_PRECISION - 1;
    }

    // 1000...
    const auto prec_ratio = precision_ratio(precision);

    // extract integer part
    auto int_part = u64(uflt);
    auto flt_part = u64(__builtin_round((uflt - f64(int_part)) * f64(prec_ratio)));
    if (flt_part >= prec_ratio) {
      flt_part -= prec_ratio;
      int_part += 1;
    }

    // add 1000... to flt_part
    // to ensure it has leading zeros when converted to string
    flt_part += prec_ratio;

    return FixFloat{int_part, flt_part};
  }
};

struct ExpFloat {
  u64 _base;  // fixed point value
  i32 _iexp;  // exponent, the actual value is _val * 10^(-_exp)

  static auto new_(f64 uflt, u32 precision) -> ExpFloat {
    const auto prec_ratio = precision_ratio(precision);

    auto exp_cnt = 0;
    auto flt_val = fast_frexp10(uflt, &exp_cnt);

    auto int_part = u64(__builtin_round(flt_val * f64(prec_ratio)));
    if (int_part / 10 >= prec_ratio) {
      int_part /= 10;
      exp_cnt += 1;
    }

    return ExpFloat{u64(int_part), exp_cnt};
  }
};

struct RevBuf {
  static constexpr usize BUF_SIZE = 128;

  char _buf[BUF_SIZE];
  usize _pos = BUF_SIZE;

 public:
  auto as_str() const -> Str {
    return Str{_buf + _pos, BUF_SIZE - _pos};
  }

  auto write_u64(u64 uval, char type = 0) noexcept -> Str {
    switch (type) {
      default:  this->push_dec(uval); break;
      case 'B':
      case 'b': this->push_bin<2>(uval); break;
      case 'O':
      case 'o': this->push_bin<8>(uval); break;
      case 'X':
      case 'x': this->push_bin<16>(uval, type); break;
    }
    return this->as_str();
  }

  auto write_ptr(usize uval, char type) noexcept -> Str {
    constexpr u32 MIN_LEN = 12;
    const auto upcase = 'A' <= type && type <= 'Z';

    this->push_bin<16>(uval, type);
    while (BUF_SIZE - _pos < MIN_LEN) {
      this->push('0');
    }
    this->push(upcase ? 'X' : 'x');
    this->push('0');
    return this->as_str();
  }

  auto write_flt(f64 val, u32 precision, char type) -> Str {
    constexpr auto MAX_UVAL = f64(num::U64::MAX);

    if (__builtin_isnan(val)) {
      return "NaN";
    }
    if (__builtin_isinf(val)) {
      return val > 0 ? Str{"inf"} : Str{"-inf"};
    }

    if (precision > MAX_PRECISION) {
      precision = MAX_PRECISION;
    }

    const auto uval = __builtin_fabs(val);
    const auto upcase = chr::is_uppercase(type);
    const auto use_exp = type == 'e' || type == 'E' || uval >= MAX_UVAL;
    if (use_exp) {
      const auto [base, iexp] = ExpFloat::new_(uval, precision);
      this->write_exp(base, iexp, upcase);
    } else {
      const auto [int_part, flt_part] = FixFloat::new_(uval, precision);
      this->write_fix(int_part, flt_part);
    }
    if (val < 0) {
      this->push('-');
    }
    return this->as_str();
  }

  void write_fix(u64 int_part, u64 flt_part) noexcept {
    if (flt_part >= 10) {
      this->push_dec(flt_part);
      _buf[_pos] = '.';
    }
    this->push_dec(int_part);
  }

  void write_exp(u64 base, i32 exp, bool upcase) noexcept {
    const auto uexp = exp < 0 ? u32(-exp) : u32(exp);
    this->push_dec(uexp);
    if (uexp < 10) this->push('0');
    this->push(exp < 0 ? '-' : '+');

    this->push(upcase ? 'E' : 'e');
    this->push_dec(base);

    if (base >= 10) {  // 12e3 -> 1.2e3
      const auto c = _buf[_pos];
      _buf[_pos] = '.';
      this->push(c);
    }
  }

 private:
  void push(char c) {
    if (_pos == 0) return;
    _buf[--_pos] = c;
  }

  void push_dec(u64 val) noexcept {
    static const char DIGITS_1[] = "0123456789";
    static const char DIGITS_2[] =
        "0001020304050607080910111213141516171819"
        "2021222324252627282930313233343536373839"
        "4041424344454647484950515253545556575859"
        "6061626364656667686970717273747576777879"
        "8081828384858687888990919293949596979899";

    // write digits
    auto uval = val > 0 ? val : 0 - val;
    for (; uval >= 100; uval /= 100) {
      const auto n = uval % 100 * 2;
      this->push(DIGITS_2[n + 1]);
      this->push(DIGITS_2[n + 0]);
    }
    if (uval >= 10) {
      const auto n = uval % 100 * 2;
      this->push(DIGITS_2[n + 1]);
      this->push(DIGITS_2[n + 0]);
    } else {
      this->push(DIGITS_1[uval]);
    }
  }

  template <u32 RADIX>
  void push_bin(u64 val, char type = 0) noexcept {
    static_assert((RADIX & (RADIX - 1)) == 0, "radix must be power of 2");
    constexpr auto MASK = RADIX - 1;

    const auto digits_upper = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const auto digits_lower = "0123456789abcdefghijklmnopqrstuvwxyz";

    // write digits
    const auto upcase = 'A' <= type && type <= 'Z';
    const auto digits = upcase ? digits_upper : digits_lower;
    auto uval = val > 0 ? val : 0 - val;
    if (uval == 0) {
      this->push('0');
    } else {
      for (; uval != 0; uval /= RADIX) {
        this->push(digits[uval & MASK]);
      }
    }

    // write sign
    if constexpr (trait::sint_<decltype(val)>) {
      if (val < 0) this->push('-');
    }
  }
};

}  // namespace

auto Spec::type(char default_type) const -> char {
  return _type ? _type : default_type;
}

auto Spec::align(char default_align) const -> char {
  return _align ? _align : default_align;
}

auto Spec::fill(char default_type) const -> char {
  return _fill ? _fill : default_type;
}

auto Spec::width() const -> u32 {
  return _width;
}

auto Spec::precision(u32 default_prec) const -> u32 {
  return _point ? _precision : default_prec;
}

auto Spec::sign(bool is_neg) const -> str::Str {
  if (is_neg) {
    return "-";
  }

  switch (_sign) {
    case '+': return "+";
    case '-': return " ";
    default:  return "";
  }
}

auto Spec::prefix() const -> str::Str {
  if (_alt != '#') {
    return "";
  }

  switch (_type) {
    case 'O':
    case 'o': return "0";
    case 'B': return "0B";
    case 'b': return "0b";
    case 'X': return "0X";
    case 'x': return "0x";
    case 'P': return "0X";
    case 'p': return "0x";
    default:  return "";
  }
}

// Debug: bool
void Debug::fmt(bool self, Formatter& f) {
  const auto s = self ? Str{"true"} : Str{"false"};
  f.write_str(s);
}

// Debug: char
void Debug::fmt(char self, Formatter& f) {
  f.write_char(self);
}

// Debug: char16_t
void Debug::fmt(char16_t self, Formatter& f) {
  const auto cp = chr::encode_utf8(self);
  const auto s = Str::from_utf8({cp.data, cp.len});
  f.write_str(s);
}

// Debug: char32_t
void Debug::fmt(char32_t self, Formatter& f) {
  const auto cp = chr::encode_utf8(self);
  const auto s = Str::from_utf8({cp.data, cp.len});
  f.write_str(s);
}

// Debug: unsigned char
void Debug::fmt(unsigned char self, Formatter& f) {
  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(self, f.type());
  f.pad_num(false, s);
}

// Debug: signed char
void Debug::fmt(signed char self, Formatter& f) {
  const auto uval = num::unsigned_abs(self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(uval, f.type());
  f.pad_num(self < 0, s);
}

// Debug: short
void Debug::fmt(short self, Formatter& f) {
  const auto uval = num::unsigned_abs(self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(uval, f.type());
  f.pad_num(self < 0, s);
}

// Debug: unsigned short
void Debug::fmt(unsigned short self, Formatter& f) {
  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(self, f.type());
  f.pad_num(false, s);
}

// Debug: int
void Debug::fmt(int self, Formatter& f) {
  const auto uval = num::unsigned_abs(self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(uval, f.type());
  f.pad_num(self < 0, s);
}

// Debug: unsigned int
void Debug::fmt(unsigned int self, Formatter& f) {
  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(self, f.type());
  f.pad_num(false, s);
}

// Debug: long
void Debug::fmt(long self, Formatter& f) {
  const auto uval = num::unsigned_abs(self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(uval, f.type());
  f.pad_num(self < 0, s);
}

// Debug: unsigned long
void Debug::fmt(unsigned long self, Formatter& f) {
  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(self, f.type());
  f.pad_num(false, s);
}

// Debug: unsigned long long
void Debug::fmt(unsigned long long self, Formatter& f) {
  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(self, f.type());
  f.pad_num(false, s);
}

// Debug: long long
void Debug::fmt(long long self, Formatter& f) {
  const auto uval = num::unsigned_abs(self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_u64(uval, f.type());
  f.pad_num(self < 0, s);
}

// Debug: float
void Debug::fmt(float self, Formatter& f) {
  constexpr u32 kDefaultPrecision = 4U;
  const auto prec = f.precision().unwrap_or(kDefaultPrecision);
  const auto uval = self < 0 ? -self : self;

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_flt(uval, prec, f.type());
  f.pad_num(self < 0, s);
}

// Debug: double
void Debug::fmt(double self, Formatter& f) {
  constexpr u32 kDefaultPrecision = 6U;
  const auto prec = f.precision().unwrap_or(kDefaultPrecision);
  const auto uval = self < 0 ? -self : self;

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_flt(uval, prec, f.type());
  f.pad_num(self < 0, s);
}

// Debug: const decltype(nullptr)
void Debug::fmt([[maybe_unused]] nullptr_t self, Formatter& f) {
  f.write_str("nullptr");
}

// Debug: const void*
void Debug::fmt(const void* self, Formatter& f) {
  const auto type = f.type();
  const auto uval = __builtin_bit_cast(usize, self);

  auto buf = fmt::RevBuf{};
  const auto s = buf.write_ptr(uval, type);
  f.write_str(s);
}

// Debug: const char*
void Debug::fmt(const char* self, Formatter& f) {
  f.pad(self);
}

}  // namespace sfc::fmt
