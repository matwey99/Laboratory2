package main

import (
	"math/bits"
	"strings"
)

// Задание 6.1: хеш-таблица с методами разрешения коллизий
// (цепочки и кукушка) и хеш-функции методами деления и умножения.

// keyToInt - полиномиальный хеш строки (h = h*131 + c); uint64 переполняется по модулю 2^64.
func keyToInt(key string) uint64 {
	var h uint64
	for i := 0; i < len(key); i++ {
		h = h*131 + uint64(key[i])
	}
	return h
}

// Метод деления: h(k) = k mod m.
func hashDivision(key string, m int) int {
	return int(keyToInt(key) % uint64(m))
}

// Метод умножения (Кнут): h(k) = floor(m * frac(k * A)), A = (sqrt(5) - 1) / 2.
// Вычисляется в 64-битной арифметике: A ~ 0x9E3779B97F4A7C15 / 2^64, старшие биты
// произведения дают floor(m * frac). Вещественные числа здесь не используются,
// потому что для больших ключей double теряет дробную часть.
const knuthA = 0x9E3779B97F4A7C15

func hashMultiplication(key string, m int) int {
	hi, _ := bits.Mul64(keyToInt(key)*knuthA, uint64(m))
	return int(hi)
}

// ---------- Метод цепочек ----------

// Каждая корзина - односвязный список FList из ЛР1.
// Для множества data = ключ; для словаря data = "ключ значение".
type ChainTable struct {
	buckets []*FList
	count   int
}

func NewChainTable(capacity int) *ChainTable {
	t := &ChainTable{buckets: make([]*FList, capacity)}
	for i := range t.buckets {
		t.buckets[i] = NewFList()
	}
	return t
}

// При заполнении (элементов больше корзин) число корзин удваивается.
func (t *ChainTable) rehash() {
	old := t.buckets
	t.buckets = make([]*FList, 2*len(old))
	for i := range t.buckets {
		t.buckets[i] = NewFList()
	}
	for _, b := range old {
		for cur := b.head; cur != nil; cur = cur.next {
			key := cur.data
			if i := strings.IndexByte(key, ' '); i >= 0 {
				key = key[:i]
			}
			t.buckets[hashDivision(key, len(t.buckets))].PushBack(cur.data)
		}
	}
}

func (t *ChainTable) bucketOf(key string) *FList {
	return t.buckets[hashDivision(key, len(t.buckets))]
}

func (t *ChainTable) Contains(key string) bool {
	return t.bucketOf(key).FindNode(key) != nil
}

// Insert добавляет ключ; false, если он уже есть (для множества).
func (t *ChainTable) Insert(key string) bool {
	if t.Contains(key) {
		return false
	}
	if t.count+1 > len(t.buckets) {
		t.rehash()
	}
	t.bucketOf(key).PushBack(key)
	t.count++
	return true
}

func (t *ChainTable) Remove(key string) bool {
	if !t.bucketOf(key).RemoveValue(key) {
		return false
	}
	t.count--
	return true
}

// Словарь: пары "ключ значение" в тех же корзинах.
func (t *ChainTable) Get(key string) (string, bool) {
	prefix := key + " "
	for cur := t.bucketOf(key).head; cur != nil; cur = cur.next {
		if strings.HasPrefix(cur.data, prefix) {
			return cur.data[len(prefix):], true
		}
	}
	return "", false
}

// Put добавляет пару, если ключа ещё нет; false, если ключ уже есть.
func (t *ChainTable) Put(key, value string) bool {
	if _, ok := t.Get(key); ok {
		return false
	}
	if t.count+1 > len(t.buckets) {
		t.rehash()
	}
	t.bucketOf(key).PushBack(key + " " + value)
	t.count++
	return true
}

func (t *ChainTable) RemoveKey(key string) bool {
	list := t.bucketOf(key)
	prefix := key + " "
	for cur := list.head; cur != nil; cur = cur.next {
		if strings.HasPrefix(cur.data, prefix) {
			list.RemoveValue(cur.data)
			t.count--
			return true
		}
	}
	return false
}

// Pairs - все пары ключ-значение (для словаря).
func (t *ChainTable) Pairs() [][2]string {
	var out [][2]string
	for _, b := range t.buckets {
		for cur := b.head; cur != nil; cur = cur.next {
			key, value := cur.data, ""
			if i := strings.IndexByte(cur.data, ' '); i >= 0 {
				key, value = cur.data[:i], cur.data[i+1:]
			}
			out = append(out, [2]string{key, value})
		}
	}
	return out
}

// ---------- Хеширование кукушки ----------

type cuckooSlot struct {
	key, value string
	used       bool
}

// Две таблицы и две хеш-функции: ключ лежит строго в одной из двух позиций.
type CuckooTable struct {
	t1, t2 []cuckooSlot
	count  int
}

func NewCuckooTable(capacity int) *CuckooTable {
	return &CuckooTable{
		t1: make([]cuckooSlot, capacity),
		t2: make([]cuckooSlot, capacity),
	}
}

// place вставляет запись, вытесняя занятые; при неудаче возвращает запись без места.
func (t *CuckooTable) place(e cuckooSlot) (cuckooSlot, bool) {
	capacity := len(t.t1)
	side := 0
	for i := 0; i < 2*capacity+1; i++ {
		table, pos := t.t1, hashDivision(e.key, capacity)
		if side == 1 {
			table, pos = t.t2, hashMultiplication(e.key, capacity)
		}
		if !table[pos].used {
			table[pos] = cuckooSlot{e.key, e.value, true}
			return e, true
		}
		table[pos], e = e, table[pos]
		side ^= 1
	}
	return e, false
}

// rebuild перестраивает таблицу с удвоенным размером и вставляет все записи заново.
func (t *CuckooTable) rebuild(pending cuckooSlot) {
	var items []cuckooSlot
	for _, s := range t.t1 {
		if s.used {
			items = append(items, s)
		}
	}
	for _, s := range t.t2 {
		if s.used {
			items = append(items, s)
		}
	}
	items = append(items, pending)
	capacity := len(t.t1)
	for {
		capacity *= 2
		t.t1 = make([]cuckooSlot, capacity)
		t.t2 = make([]cuckooSlot, capacity)
		ok := true
		for _, it := range items {
			if _, placed := t.place(it); !placed {
				ok = false
				break
			}
		}
		if ok {
			return
		}
	}
}

func (t *CuckooTable) find(key string) *cuckooSlot {
	capacity := len(t.t1)
	s1 := &t.t1[hashDivision(key, capacity)]
	if s1.used && s1.key == key {
		return s1
	}
	s2 := &t.t2[hashMultiplication(key, capacity)]
	if s2.used && s2.key == key {
		return s2
	}
	return nil
}

func (t *CuckooTable) Contains(key string) bool {
	return t.find(key) != nil
}

func (t *CuckooTable) Get(key string) (string, bool) {
	s := t.find(key)
	if s == nil {
		return "", false
	}
	return s.value, true
}

func (t *CuckooTable) Put(key, value string) bool {
	if t.Contains(key) {
		return false
	}
	if homeless, ok := t.place(cuckooSlot{key, value, true}); !ok {
		t.rebuild(homeless)
	}
	t.count++
	return true
}

func (t *CuckooTable) RemoveKey(key string) bool {
	s := t.find(key)
	if s == nil {
		return false
	}
	*s = cuckooSlot{}
	t.count--
	return true
}

func (t *CuckooTable) Pairs() [][2]string {
	var out [][2]string
	for _, s := range append(append([]cuckooSlot{}, t.t1...), t.t2...) {
		if s.used {
			out = append(out, [2]string{s.key, s.value})
		}
	}
	return out
}
