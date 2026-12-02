package main

// Задание 7 (вариант 2): LFU-кэш. Вытесняется элемент с наименьшим числом обращений;
// при равенстве - наименее давно использованный. GET считается обращением.

type lfuEntry struct {
	key, value string
	freq       int
	lastUse    int64
}

type LfuCache struct {
	capacity int
	tick     int64
	entries  []lfuEntry
}

func NewLfuCache(capacity int) *LfuCache {
	return &LfuCache{capacity: capacity}
}

func (c *LfuCache) find(key string) int {
	for i := range c.entries {
		if c.entries[i].key == key {
			return i
		}
	}
	return -1
}

func (c *LfuCache) Set(key, value string) {
	if c.capacity == 0 {
		return
	}
	c.tick++
	if i := c.find(key); i >= 0 {
		c.entries[i].value = value
		c.entries[i].lastUse = c.tick
		return
	}
	if len(c.entries) == c.capacity {
		victim := 0
		for i := 1; i < len(c.entries); i++ {
			a, b := c.entries[i], c.entries[victim]
			if a.freq < b.freq || (a.freq == b.freq && a.lastUse < b.lastUse) {
				victim = i
			}
		}
		c.entries = append(c.entries[:victim], c.entries[victim+1:]...)
	}
	c.entries = append(c.entries, lfuEntry{key: key, value: value, lastUse: c.tick})
}

func (c *LfuCache) Get(key string) (string, bool) {
	c.tick++
	i := c.find(key)
	if i < 0 {
		return "", false
	}
	c.entries[i].freq++
	c.entries[i].lastUse = c.tick
	return c.entries[i].value, true
}
