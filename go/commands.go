package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"time"
)

// Команды лабораторной работы №2: множество, хеш-таблица, римские цифры,
// а также команды, которые читают данные со стандартного ввода или из запроса.

var stdin = bufio.NewReader(os.Stdin)

// ---------- Множество (E) ----------

// SETADD / SETDEL / SET_AT имя значение
func runSet(db *Database, w []string) bool {
	cmd, n := w[0], len(w)
	if n != 3 {
		printError("usage: SETADD|SETDEL|SET_AT name value")
		return false
	}
	if cmd == "SETADD" {
		c := db.getOrCreate(w[1], 'E')
		if c == nil {
			printError("name used by another type")
			return false
		}
		ok := c.set.Add(w[2])
		printBool(ok)
		return ok
	}
	c := db.getExisting(w[1], 'E')
	if cmd == "SETDEL" {
		ok := c != nil && c.set.Del(w[2])
		printBool(ok)
		return ok
	}
	printBool(c != nil && c.set.Contains(w[2]))
	return false
}

// ---------- Хеш-таблица (H) ----------

// setHashMethod выбирает метод разрешения коллизий контейнера.
func setHashMethod(c *Container, cuckoo bool) {
	if c.cuckoo == cuckoo {
		return
	}
	if cuckoo {
		c.hmap = nil
		c.ctab = NewCuckooTable(16)
	} else {
		c.ctab = nil
		c.hmap = NewChainTable(16)
	}
	c.cuckoo = cuckoo
}

func hashGet(c *Container, key string) (string, bool) {
	if c.cuckoo {
		return c.ctab.Get(key)
	}
	return c.hmap.Get(key)
}

func hashPut(c *Container, key, value string) bool {
	if c.cuckoo {
		return c.ctab.Put(key, value)
	}
	return c.hmap.Put(key, value)
}

func hashDel(c *Container, key string) bool {
	if c.cuckoo {
		return c.ctab.RemoveKey(key)
	}
	return c.hmap.RemoveKey(key)
}

func hashPairs(c *Container) [][2]string {
	if c.cuckoo {
		return c.ctab.Pairs()
	}
	return c.hmap.Pairs()
}

// HCREATE имя chain|cuckoo; HSET/HGET/HDEL имя ключ [значение]
func runHash(db *Database, w []string) bool {
	cmd, n := w[0], len(w)
	if cmd == "HCREATE" && n == 3 {
		if db.find(w[1]) != nil {
			printError("name already used")
			return false
		}
		if w[2] != "chain" && w[2] != "cuckoo" {
			printError("method must be chain or cuckoo")
			return false
		}
		c := db.getOrCreate(w[1], 'H')
		setHashMethod(c, w[2] == "cuckoo")
		fmt.Println("-> OK")
		return true
	}
	if n < 2 {
		printError("no name")
		return false
	}
	c := db.getExisting(w[1], 'H')
	if c == nil {
		printError("table not found")
		return false
	}
	if cmd == "HSET" && n == 4 {
		ok := hashPut(c, w[2], w[3])
		printBool(ok)
		return ok
	}
	if cmd == "HGET" && n == 3 {
		value, ok := hashGet(c, w[2])
		if ok {
			fmt.Println("-> " + value)
		} else {
			printError("key not found")
		}
		return false
	}
	if cmd == "HDEL" && n == 3 {
		ok := hashDel(c, w[2])
		printBool(ok)
		return ok
	}
	printError("unknown command or wrong arguments")
	return false
}

// ---------- Римские цифры (через хеш-таблицу) ----------

// ROMAN имя число: результат сохраняется в таблицу; повтор берётся из неё.
func runRoman(db *Database, w []string) bool {
	if len(w) != 3 {
		printError("usage: ROMAN name number")
		return false
	}
	num, ok := toInt(w[2])
	if !ok {
		printError("number expected")
		return false
	}
	c := db.getOrCreate(w[1], 'H')
	if c == nil {
		printError("name used by another type")
		return false
	}
	key := strconv.Itoa(num)
	if cached, found := hashGet(c, key); found {
		fmt.Println("-> " + cached + " (from table)")
		return false
	}
	roman := ToRoman(num)
	hashPut(c, key, roman)
	fmt.Println("-> " + roman)
	return true
}

// ---------- Команды без файла ----------

// runStandalone выполняет LOGIC, HIST, TURTLES, AVL, LFU, HASHBENCH.
func runStandalone(query string, w []string) {
	cmd, n := w[0], len(w)
	switch cmd {
	case "LOGIC":
		// выражение - всё, что после команды (пробелы внутри допускаются)
		expr := query[len(cmd):]
		value, err := EvaluateLogic(expr)
		if err != nil {
			printError(err.Error())
			return
		}
		fmt.Println("-> " + strconv.Itoa(value))
	case "HIST":
		text := ""
		if len(query) > len(cmd)+1 {
			text = query[len(cmd)+1:]
		} else {
			line, _ := stdin.ReadString('\n')
			text = line
		}
		PrintHistogram(text)
	case "TURTLES":
		var count int
		fmt.Fscan(stdin, &count)
		statements := make([]Statement, count)
		for i := range statements {
			fmt.Fscan(stdin, &statements[i].Ahead, &statements[i].Behind)
		}
		fmt.Println("-> " + strconv.Itoa(MaxTruthfulTurtles(statements)))
	case "AVL":
		var values []int
		for {
			var x int
			if _, err := fmt.Fscan(stdin, &x); err != nil || x == 0 {
				break
			}
			values = append(values, x)
		}
		if IsAvlBalanced(values) {
			fmt.Println("-> YES")
		} else {
			fmt.Println("-> NO")
		}
	case "LFU":
		var capacity, q int
		fmt.Fscan(stdin, &capacity, &q)
		cache := NewLfuCache(capacity)
		for i := 0; i < q; i++ {
			var op, key string
			fmt.Fscan(stdin, &op, &key)
			if op == "SET" {
				var value string
				fmt.Fscan(stdin, &value)
				cache.Set(key, value)
			} else {
				if value, ok := cache.Get(key); ok {
					fmt.Println(value)
				} else {
					fmt.Println("-1")
				}
			}
		}
	case "HASHBENCH":
		if n != 3 {
			printError("usage: HASHBENCH chain|cuckoo N")
			return
		}
		count, ok := toInt(w[2])
		if !ok {
			printError("number expected")
			return
		}
		hashBench(w[1], count)
	}
}

// hashBench - эмпирический замер: вставка N ключей и проверка наличия каждого.
func hashBench(kind string, count int) {
	start := time.Now()
	allFound := true
	switch kind {
	case "chain":
		t := NewChainTable(16)
		for i := 0; i < count; i++ {
			t.Insert("key" + strconv.Itoa(i))
		}
		for i := 0; i < count; i++ {
			allFound = allFound && t.Contains("key"+strconv.Itoa(i))
		}
	case "cuckoo":
		t := NewCuckooTable(16)
		for i := 0; i < count; i++ {
			t.Put("key"+strconv.Itoa(i), "v")
		}
		for i := 0; i < count; i++ {
			allFound = allFound && t.Contains("key"+strconv.Itoa(i))
		}
	default:
		printError("table must be chain or cuckoo")
		return
	}
	ms := float64(time.Since(start).Microseconds()) / 1000
	found := "NO"
	if allFound {
		found = "YES"
	}
	fmt.Printf("-> %s: %d keys, %.4f ms, all found: %s\n", kind, count, ms, found)
}
