# Step 3: HuffmanTree — 64-bit frequencies + incremental decode

Modify `HuffmanTree.hpp` and `HuffmanTree.cpp`, plus `MinHeap.hpp/.cpp`
(frequency type). Independent of steps 1, 2, 4.

## MinHeap / Node changes

- `Node::frequency`: `int` → `uint64_t`.
- `MinHeap::addNode(int val, uint8_t key)` → `addNode(uint64_t val, uint8_t key)`.
- `Node` ctors taking `int x` → `uint64_t x`.
- All other heap logic unchanged.

## HuffmanTree changes

Keep:
- `HuffmanTree(MinHeap heap)` ctor (build from frequencies).
- `HuffmanTree(queue<bool> binary_tree)` ctor (rebuild from bit blob).
- `binary_tree()` — the tree blob encoding is REUSED unchanged in the new
  format (see `00-overview.md`).
- `map_tree()` — byte → code bits, used by the compressor.

Add to the class:

```cpp
public:
    // Incremental decoder. Start at the root; feed one bit at a time.
    // step() returns true when a full code was completed, and then
    // `out` holds the decoded byte. After a leaf, the decoder is
    // automatically back at the root for the next byte.
    class Decoder {
    public:
        explicit Decoder(const HuffmanTree &tree);
        bool step(bool bit, uint8_t &out_byte);
    private:
        const Node &root_;   // reference to tree's root
        const Node *cur_;    // current node during walk
    };

    const Node &root_node() const { return root; }
```

- `Decoder` ctor: `cur_ = &root_`.
- `Decoder::step(bit, out)`:
  ```
  cur_ = bit ? cur_->right : cur_->left;
  if (cur_->isLeaf) { out_byte = cur_->key; cur_ = &root_; return true; }
  return false;
  ```
  (If `cur_` becomes nullptr → corrupted archive → throw `runtime_error`.)
- The root in the single-symbol edge case is a non-leaf with `left` a leaf
  and `right == nullptr`; `binary_tree()`/`map_tree()`/decoding all start
  from `root.left` via the first bit, so this works as-is.

Remove (no longer needed):
- `find_by_path(vector<bool> path)` — O(depth) node copy per bit, only used
  by the old decoder.
- `print()` / `print_helper` — debug only (optional to remove).

## Verification (standalone)

Throwaway test: build a tree from a small freq map, encode a string via
`map_tree()` into bits, decode with `Decoder`, assert round-trip. Delete test.
