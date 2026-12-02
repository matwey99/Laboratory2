package main

// Задание 5 (вариант 3): АВЛ-дерево. Вставка с балансировкой (LL, RR, LR, RL),
// затем рекурсивная проверка |высота(левое) - высота(правое)| <= 1.

type avlNode struct {
	key, height int
	left, right *avlNode
}

func avlHeight(n *avlNode) int {
	if n == nil {
		return 0
	}
	return n.height
}

func updateHeight(n *avlNode) {
	n.height = 1 + max(avlHeight(n.left), avlHeight(n.right))
}

func rotateRight(y *avlNode) *avlNode {
	x := y.left
	y.left = x.right
	x.right = y
	updateHeight(y)
	updateHeight(x)
	return x
}

func rotateLeft(x *avlNode) *avlNode {
	y := x.right
	x.right = y.left
	y.left = x
	updateHeight(x)
	updateHeight(y)
	return y
}

func avlInsert(n *avlNode, key int) *avlNode {
	if n == nil {
		return &avlNode{key: key, height: 1}
	}
	if key < n.key {
		n.left = avlInsert(n.left, key)
	} else if key > n.key {
		n.right = avlInsert(n.right, key)
	} else {
		return n
	}
	updateHeight(n)
	balance := avlHeight(n.left) - avlHeight(n.right)
	if balance > 1 && key < n.left.key {
		return rotateRight(n)
	}
	if balance < -1 && key > n.right.key {
		return rotateLeft(n)
	}
	if balance > 1 && key > n.left.key {
		n.left = rotateLeft(n.left)
		return rotateRight(n)
	}
	if balance < -1 && key < n.right.key {
		n.right = rotateRight(n.right)
		return rotateLeft(n)
	}
	return n
}

func checkBalance(n *avlNode) bool {
	if n == nil {
		return true
	}
	diff := avlHeight(n.left) - avlHeight(n.right)
	if diff < -1 || diff > 1 {
		return false
	}
	return checkBalance(n.left) && checkBalance(n.right)
}

// IsAvlBalanced строит дерево из значений и проверяет его сбалансированность.
func IsAvlBalanced(values []int) bool {
	var root *avlNode
	for _, v := range values {
		root = avlInsert(root, v)
	}
	return checkBalance(root)
}
