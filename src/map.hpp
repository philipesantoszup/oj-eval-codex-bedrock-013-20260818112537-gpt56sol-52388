/**
 * A map implemented with an AVL tree.
 */
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<class Key, class T, class Compare = std::less<Key> >
class map {
 public:
  typedef pair<const Key, T> value_type;

 private:
  struct node_base {
    node_base *parent;
    node_base *left;
    node_base *right;
    int height;

    node_base() : parent(NULL), left(NULL), right(NULL), height(1) {}
  };

  struct node : node_base {
    value_type value;

    explicit node(const value_type &other) : node_base(), value(other) {}
  };

  node_base header;
  size_t element_count;
  Compare compare;

  static int get_height(const node_base *p) {
    return p == NULL ? 0 : p->height;
  }

  static void update_height(node_base *p) {
    const int left_height = get_height(p->left);
    const int right_height = get_height(p->right);
    p->height = (left_height > right_height ? left_height : right_height) + 1;
  }

  static node_base *minimum(node_base *p) {
    if (p == NULL) return NULL;
    while (p->left != NULL) p = p->left;
    return p;
  }

  static node_base *maximum(node_base *p) {
    if (p == NULL) return NULL;
    while (p->right != NULL) p = p->right;
    return p;
  }

  static const Key &key_of(const node_base *p) {
    return static_cast<const node *>(p)->value.first;
  }

  void reset_header() {
    header.parent = NULL;
    header.left = &header;
    header.right = &header;
    header.height = 0;
  }

  void replace_node(node_base *old_node, node_base *new_node) {
    node_base *parent = old_node->parent;
    if (parent == &header) {
      header.parent = new_node;
    } else if (parent->left == old_node) {
      parent->left = new_node;
    } else {
      parent->right = new_node;
    }
    if (new_node != NULL) new_node->parent = parent;
  }

  node_base *rotate_left(node_base *root) {
    node_base *new_root = root->right;
    node_base *parent = root->parent;
    root->right = new_root->left;
    if (root->right != NULL) root->right->parent = root;
    new_root->left = root;
    root->parent = new_root;
    new_root->parent = parent;
    if (parent == &header) {
      header.parent = new_root;
    } else if (parent->left == root) {
      parent->left = new_root;
    } else {
      parent->right = new_root;
    }
    update_height(root);
    update_height(new_root);
    return new_root;
  }

  node_base *rotate_right(node_base *root) {
    node_base *new_root = root->left;
    node_base *parent = root->parent;
    root->left = new_root->right;
    if (root->left != NULL) root->left->parent = root;
    new_root->right = root;
    root->parent = new_root;
    new_root->parent = parent;
    if (parent == &header) {
      header.parent = new_root;
    } else if (parent->left == root) {
      parent->left = new_root;
    } else {
      parent->right = new_root;
    }
    update_height(root);
    update_height(new_root);
    return new_root;
  }

  void rebalance_from(node_base *current) {
    while (current != NULL && current != &header) {
      update_height(current);
      node_base *subtree_root = current;
      const int balance = get_height(current->left) - get_height(current->right);
      if (balance > 1) {
        if (get_height(current->left->left) <
            get_height(current->left->right)) {
          rotate_left(current->left);
        }
        subtree_root = rotate_right(current);
      } else if (balance < -1) {
        if (get_height(current->right->right) <
            get_height(current->right->left)) {
          rotate_right(current->right);
        }
        subtree_root = rotate_left(current);
      }
      current = subtree_root->parent;
    }
  }

  static void destroy_tree(node_base *root) {
    if (root == NULL) return;
    destroy_tree(root->left);
    destroy_tree(root->right);
    delete static_cast<node *>(root);
  }

  static node_base *clone_tree(const node_base *source, node_base *parent) {
    if (source == NULL) return NULL;
    node *copy = new node(static_cast<const node *>(source)->value);
    copy->parent = parent;
    copy->height = source->height;
    try {
      copy->left = clone_tree(source->left, copy);
      copy->right = clone_tree(source->right, copy);
    } catch (...) {
      destroy_tree(copy->left);
      destroy_tree(copy->right);
      delete copy;
      throw;
    }
    return copy;
  }

  node_base *find_node(const Key &key) const {
    node_base *current = header.parent;
    while (current != NULL) {
      if (compare(key, key_of(current))) {
        current = current->left;
      } else if (compare(key_of(current), key)) {
        current = current->right;
      } else {
        return current;
      }
    }
    return NULL;
  }

 public:
  class const_iterator;

  class iterator {
    friend class map;
    friend class const_iterator;

   private:
    node_base *current;
    node_base *owner;

    iterator(node_base *where, node_base *sentinel)
        : current(where), owner(sentinel) {}

   public:
    iterator() : current(NULL), owner(NULL) {}
    iterator(const iterator &other)
        : current(other.current), owner(other.owner) {}
    iterator &operator=(const iterator &other) {
      current = other.current;
      owner = other.owner;
      return *this;
    }

    iterator operator++(int) {
      iterator old(*this);
      ++(*this);
      return old;
    }

    iterator &operator++() {
      if (current == NULL || owner == NULL || current == owner)
        throw invalid_iterator();
      if (current->right != NULL) {
        current = minimum(current->right);
      } else {
        node_base *parent = current->parent;
        while (parent != owner && current == parent->right) {
          current = parent;
          parent = parent->parent;
        }
        current = parent;
      }
      return *this;
    }

    iterator operator--(int) {
      iterator old(*this);
      --(*this);
      return old;
    }

    iterator &operator--() {
      if (current == NULL || owner == NULL) throw invalid_iterator();
      if (current == owner) {
        if (owner->right == owner) throw invalid_iterator();
        current = owner->right;
        return *this;
      }
      if (current == owner->left) throw invalid_iterator();
      if (current->left != NULL) {
        current = maximum(current->left);
      } else {
        node_base *parent = current->parent;
        while (parent != owner && current == parent->left) {
          current = parent;
          parent = parent->parent;
        }
        if (parent == owner) throw invalid_iterator();
        current = parent;
      }
      return *this;
    }

    value_type &operator*() const {
      if (current == NULL || owner == NULL || current == owner)
        throw invalid_iterator();
      return static_cast<node *>(current)->value;
    }

    bool operator==(const iterator &rhs) const {
      return current == rhs.current && owner == rhs.owner;
    }
    bool operator==(const const_iterator &rhs) const;

    bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
    bool operator!=(const const_iterator &rhs) const;

    value_type *operator->() const { return &operator*(); }
  };

  class const_iterator {
    friend class map;
    friend class iterator;

   private:
    node_base *current;
    node_base *owner;

    const_iterator(node_base *where, node_base *sentinel)
        : current(where), owner(sentinel) {}

   public:
    const_iterator() : current(NULL), owner(NULL) {}
    const_iterator(const const_iterator &other)
        : current(other.current), owner(other.owner) {}
    const_iterator(const iterator &other)
        : current(other.current), owner(other.owner) {}
    const_iterator &operator=(const const_iterator &other) {
      current = other.current;
      owner = other.owner;
      return *this;
    }
    const_iterator &operator=(const iterator &other) {
      current = other.current;
      owner = other.owner;
      return *this;
    }

    const_iterator operator++(int) {
      const_iterator old(*this);
      ++(*this);
      return old;
    }

    const_iterator &operator++() {
      if (current == NULL || owner == NULL || current == owner)
        throw invalid_iterator();
      if (current->right != NULL) {
        current = minimum(current->right);
      } else {
        node_base *parent = current->parent;
        while (parent != owner && current == parent->right) {
          current = parent;
          parent = parent->parent;
        }
        current = parent;
      }
      return *this;
    }

    const_iterator operator--(int) {
      const_iterator old(*this);
      --(*this);
      return old;
    }

    const_iterator &operator--() {
      if (current == NULL || owner == NULL) throw invalid_iterator();
      if (current == owner) {
        if (owner->right == owner) throw invalid_iterator();
        current = owner->right;
        return *this;
      }
      if (current == owner->left) throw invalid_iterator();
      if (current->left != NULL) {
        current = maximum(current->left);
      } else {
        node_base *parent = current->parent;
        while (parent != owner && current == parent->left) {
          current = parent;
          parent = parent->parent;
        }
        if (parent == owner) throw invalid_iterator();
        current = parent;
      }
      return *this;
    }

    const value_type &operator*() const {
      if (current == NULL || owner == NULL || current == owner)
        throw invalid_iterator();
      return static_cast<const node *>(current)->value;
    }

    bool operator==(const const_iterator &rhs) const {
      return current == rhs.current && owner == rhs.owner;
    }
    bool operator==(const iterator &rhs) const {
      return current == rhs.current && owner == rhs.owner;
    }

    bool operator!=(const const_iterator &rhs) const {
      return !(*this == rhs);
    }

    bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

    const value_type *operator->() const { return &operator*(); }
  };

  map() : header(), element_count(0), compare() { reset_header(); }

  map(const map &other)
      : header(), element_count(0), compare(other.compare) {
    reset_header();
    header.parent = clone_tree(other.header.parent, &header);
    element_count = other.element_count;
    if (header.parent != NULL) {
      header.left = minimum(header.parent);
      header.right = maximum(header.parent);
    }
  }

  map &operator=(const map &other) {
    if (this == &other) return *this;
    Compare new_compare(other.compare);
    node_base *new_root = clone_tree(other.header.parent, &header);
    try {
      compare = new_compare;
    } catch (...) {
      destroy_tree(new_root);
      throw;
    }
    destroy_tree(header.parent);
    header.parent = new_root;
    element_count = other.element_count;
    if (new_root == NULL) {
      header.left = header.right = &header;
    } else {
      new_root->parent = &header;
      header.left = minimum(new_root);
      header.right = maximum(new_root);
    }
    return *this;
  }

  ~map() { destroy_tree(header.parent); }

  T &at(const Key &key) {
    node_base *result = find_node(key);
    if (result == NULL) throw index_out_of_bound();
    return static_cast<node *>(result)->value.second;
  }

  const T &at(const Key &key) const {
    node_base *result = find_node(key);
    if (result == NULL) throw index_out_of_bound();
    return static_cast<const node *>(result)->value.second;
  }

  T &operator[](const Key &key) {
    node_base *result = find_node(key);
    if (result != NULL) return static_cast<node *>(result)->value.second;
    return insert(value_type(key, T())).first->second;
  }

  const T &operator[](const Key &key) const { return at(key); }

  iterator begin() { return iterator(header.left, &header); }
  const_iterator cbegin() const {
    node_base *sentinel = const_cast<node_base *>(&header);
    return const_iterator(header.left, sentinel);
  }
  iterator end() { return iterator(&header, &header); }
  const_iterator cend() const {
    node_base *sentinel = const_cast<node_base *>(&header);
    return const_iterator(sentinel, sentinel);
  }

  bool empty() const { return element_count == 0; }
  size_t size() const { return element_count; }

  void clear() {
    destroy_tree(header.parent);
    element_count = 0;
    reset_header();
  }

  pair<iterator, bool> insert(const value_type &value) {
    node_base *parent = &header;
    node_base *current = header.parent;
    bool insert_left = true;
    while (current != NULL) {
      parent = current;
      if (compare(value.first, key_of(current))) {
        insert_left = true;
        current = current->left;
      } else if (compare(key_of(current), value.first)) {
        insert_left = false;
        current = current->right;
      } else {
        return pair<iterator, bool>(iterator(current, &header), false);
      }
    }

    node *added = new node(value);
    added->parent = parent;
    if (parent == &header) {
      header.parent = added;
      header.left = header.right = added;
    } else if (insert_left) {
      parent->left = added;
      if (header.left == parent) header.left = added;
    } else {
      parent->right = added;
      if (header.right == parent) header.right = added;
    }
    ++element_count;
    rebalance_from(parent);
    return pair<iterator, bool>(iterator(added, &header), true);
  }

  void erase(iterator pos) {
    if (pos.owner != &header || pos.current == NULL || pos.current == &header)
      throw invalid_iterator();

    node_base *removed = pos.current;
    node_base *rebalance_start;
    if (removed->left == NULL) {
      rebalance_start = removed->parent;
      replace_node(removed, removed->right);
    } else if (removed->right == NULL) {
      rebalance_start = removed->parent;
      replace_node(removed, removed->left);
    } else {
      node_base *successor = minimum(removed->right);
      if (successor->parent == removed) {
        rebalance_start = successor;
        replace_node(removed, successor);
        successor->left = removed->left;
        successor->left->parent = successor;
      } else {
        rebalance_start = successor->parent;
        replace_node(successor, successor->right);
        successor->right = removed->right;
        successor->right->parent = successor;
        replace_node(removed, successor);
        successor->left = removed->left;
        successor->left->parent = successor;
      }
      successor->height = removed->height;
    }

    delete static_cast<node *>(removed);
    --element_count;
    if (element_count == 0) {
      reset_header();
    } else {
      header.left = minimum(header.parent);
      header.right = maximum(header.parent);
      rebalance_from(rebalance_start);
    }
  }

  size_t count(const Key &key) const { return find_node(key) == NULL ? 0 : 1; }

  iterator find(const Key &key) {
    node_base *result = find_node(key);
    return iterator(result == NULL ? &header : result, &header);
  }

  const_iterator find(const Key &key) const {
    node_base *sentinel = const_cast<node_base *>(&header);
    node_base *result = find_node(key);
    return const_iterator(result == NULL ? sentinel : result, sentinel);
  }
};

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator==(
    const typename map<Key, T, Compare>::const_iterator &rhs) const {
  return current == rhs.current && owner == rhs.owner;
}

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator!=(
    const typename map<Key, T, Compare>::const_iterator &rhs) const {
  return !(*this == rhs);
}

}  // namespace sjtu

#endif
