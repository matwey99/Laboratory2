package main

// Задание 2: АТД Множество на хеш-таблице с цепочками (все операции O(1) в среднем).

type Set struct {
	table *ChainTable
}

func NewSet() *Set {
	return &Set{table: NewChainTable(16)}
}

func (s *Set) Add(value string) bool      { return s.table.Insert(value) }
func (s *Set) Del(value string) bool      { return s.table.Remove(value) }
func (s *Set) Contains(value string) bool { return s.table.Contains(value) }
func (s *Set) Size() int                  { return s.table.count }

// Items - все элементы множества (порядок не важен).
func (s *Set) Items() []string {
	var items []string
	for _, b := range s.table.buckets {
		for cur := b.head; cur != nil; cur = cur.next {
			items = append(items, cur.data)
		}
	}
	return items
}
