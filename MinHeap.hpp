#pragma once
#include <vector>
#include <cstdint>

using namespace std;

class Node
{
public:
	uint64_t frequency;
	uint8_t key;
	Node *left;
	Node *right;
	bool isLeaf;

	Node();
	Node(uint64_t x);
	Node(uint64_t x, uint8_t key);
	Node(uint64_t x, bool leaf, uint8_t key);
	Node(Node *x);
};

class MinHeap
{
public:
	MinHeap();

	void addNode(uint64_t val, uint8_t key);
	void addNode(Node val);
	Node pop();
	Node top();
	void print();
	size_t size();

private:
	vector<Node> storage;
};