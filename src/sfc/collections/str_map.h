#pragma once

#include "sfc/collections/str_set.h"

namespace sfc::collections {

template <class T>
class StrMap {
  StrSet _keys;
  List<T> _vals;

  StrMap(StrSet keys, List<T> vals) noexcept : _keys{mem::move(keys)}, _vals{mem::move(vals)} {}

 public:
  static auto new_() -> StrMap {
    return StrMap{StrSet::new_(), List<T>::new_()};
  }

  static auto with_capacity(usize capacity) -> StrMap {
    return StrMap{StrSet::with_capacity(capacity), List<T>::with_capacity(capacity)};
  }

 public:
  auto capacity() const -> usize {
    return _vals.capacity();
  }

  auto len() const -> usize {
    return _vals.len();
  }

  auto get(Str key) const -> Option<const T&> {
    const auto uid = _keys.search(key);
    if (!uid) {
      return None{};
    }
    return _vals[*uid];
  }

  auto get_mut(Str key) -> Option<T&> {
    const auto uid = _keys.search(key);
    if (!uid) {
      return None{};
    }
    return _vals[*uid];
  }

  // Returns `val` back to the caller if the key already exists. Panics if the key is too long.
  auto try_insert(Str key, T val) -> Option<T> {
    const auto uid = _keys.insert(key);
    if (uid < _vals.len()) {
      // key already exists, return val back to caller
      return mem::move(val);
    }

    _vals.reserve(1);
    _vals.push(mem::move(val));
    return None{};
  }

  // Returns the old value if the key already exists. Panics if the key is too long.
  auto insert(Str key, T val) -> Option<T> {
    const auto uid = _keys.insert(key);
    if (uid < _vals.len()) {
      // key already exists, replace the value and return the old value
      return mem::replace(_vals[uid], mem::move(val));
    }

    _vals.reserve(1);
    _vals.push(mem::move(val));
    return None{};
  }

  void reserve(usize add_cnt) {
    _keys.reserve(add_cnt);
    _vals.reserve(add_cnt);
  }

 public:
  struct Iter;
  auto iter() const -> Iter {
    return Iter{{}, _keys.iter(), _vals.iter()};
  }

  // trait: serde::Serialize
  auto serialize(auto&& ser) const {
    auto imp = ser.serialize_map();
    this->iter().for_each([&](auto&& item) {
      const auto& [key, val] = item;
      imp.serialize_entry(key, val);
    });
    imp.finish();
  }

  // trait: serde::Deserialize
  template <class D, class E = typename D::Error>
  static auto deserialize(D& des) -> Result<StrMap<T>, E> {
    auto res = StrMap::new_();
    auto f = [&](Str key, T val) { (void)res.insert(key, mem::move(val)); };

    _TRY(des.as_map().template for_each<T>(f));
    return res;
  }
};

template <class T>
struct StrMap<T>::Iter : iter::Iterator<Tuple<Str, const T&>> {
  using Item = Tuple<Str, const T&>;
  StrSet::Iter _keys;
  slice::Iter<const T> _vals;

 public:
  auto next() -> Option<Item> {
    if (_vals.len() == 0) {
      return None{};
    }
    return Item{_keys.next().unwrap(), _vals.next().unwrap()};
  }
};

}  // namespace sfc::collections
