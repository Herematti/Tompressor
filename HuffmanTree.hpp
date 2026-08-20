#pragma once
#include "MinHeap.hpp"
#include <iostream>
#include <queue>
#include <map>
#include <stdexcept>

using namespace std;

class HuffmanTree
{
private:
	Node root;

	void binary_tree_helper(Node *node, bool direction, vector<bool> &bits);
	void map_tree_helper(Node *node, map<uint8_t, vector<bool>> &map_final, vector<bool> path);

public:
	HuffmanTree(MinHeap heap);
	HuffmanTree(queue<bool> binary_tree);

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

	vector<bool> binary_tree();
	map<uint8_t, vector<bool>> map_tree();
	const Node &root_node() const { return root; }
};