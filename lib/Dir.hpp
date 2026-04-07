#pragma once

#include <filesystem>
#include <iterator>
#include <memory>

namespace fs = std::filesystem;

class AnyDirIterator {
 public:
  using iterator_category = std::input_iterator_tag;
  using value_type = std::filesystem::path;
  using difference_type = std::ptrdiff_t;
  using pointer = value_type*;
  using reference = value_type;

 private:
  struct DirIteratorConcept {
    virtual ~DirIteratorConcept() = default;
    virtual fs::path dereference() const = 0;
    virtual bool equals(const DirIteratorConcept* other) const = 0;
    virtual void increment() = 0;
    virtual std::unique_ptr<DirIteratorConcept> clone() const = 0;
  };

  template <typename It>
  class DirIteratorModel final : public DirIteratorConcept {
   private:
    It iterator;

   public:
    DirIteratorModel(It it) : iterator(std::move(it)) {
    }

    fs::path dereference() const override {
      return iterator->path();
    }

    bool equals(const DirIteratorConcept* other) const override {
      auto casted = dynamic_cast<const DirIteratorModel<It>*>(other);

      if (casted == nullptr)
        return false;

      return iterator == casted->iterator;
    }

    void increment() override {
      ++iterator;
    }

    std::unique_ptr<DirIteratorConcept> clone() const override {
      return std::make_unique<DirIteratorModel<It>>(iterator);
    }
  };

  std::unique_ptr<DirIteratorConcept> ptr;

 public:
  AnyDirIterator() = default;

  AnyDirIterator(fs::directory_iterator it)
      : ptr(std::make_unique<DirIteratorModel<fs::directory_iterator>>(
            std::move(it))) {
  }

  AnyDirIterator(fs::recursive_directory_iterator it)
      : ptr(std::make_unique<
            DirIteratorModel<fs::recursive_directory_iterator>>(
            std::move(it))) {
  }

  AnyDirIterator(const AnyDirIterator& other) {
    ptr = other.ptr ? other.ptr->clone() : nullptr;
  }

  AnyDirIterator& operator=(const AnyDirIterator& other) {
    if (this != &other)
      ptr = other.ptr ? other.ptr->clone() : nullptr;
    return *this;
  }

  AnyDirIterator(AnyDirIterator&&) noexcept = default;
  AnyDirIterator& operator=(AnyDirIterator&&) noexcept = default;

  fs::path operator*() const {
    return ptr->dereference();
  }

  bool operator==(const AnyDirIterator& other) const {
    if (!ptr and !other.ptr)
      return true;

    if (!ptr or !other.ptr)
      return false;

    return ptr->equals(other.ptr.get());
  }

  bool operator!=(const AnyDirIterator& other) const {
    return !(*this == other);
  }

  AnyDirIterator& operator++() {
    if (ptr)
      ptr->increment();
    return *this;
  }
};

class DirView {
 private:
  const fs::path root_path_;
  bool recursive_;

 public:
  DirView(const fs::path path, bool is_rec)
      : root_path_(std::move(path)), recursive_(is_rec) {
  }

  auto begin() const {
    if (recursive_) {
      return AnyDirIterator(fs::recursive_directory_iterator(root_path_));
    } else {
      return AnyDirIterator(fs::directory_iterator(root_path_));
    }
  }

  auto end() const {
    if (recursive_) {
      return AnyDirIterator(fs::recursive_directory_iterator());
    } else {
      return AnyDirIterator(fs::directory_iterator());
    }
  }
};

inline auto Dir(fs::path path, bool is_recursive = false) {
  return DirView(std::move(path), is_recursive);
}
