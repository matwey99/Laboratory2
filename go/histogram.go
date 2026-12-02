package main

import (
	"fmt"
	"strconv"
)

// Задание 4 (вариант 6): гистограмма частот символов на динамическом массиве Array из ЛР1.

func addChar(chars, counts *Array, c byte) {
	key := string([]byte{c})
	for i := 0; i < chars.Length(); i++ {
		item, _ := chars.GetAt(i)
		if item == key {
			cntStr, _ := counts.GetAt(i)
			cnt, _ := strconv.Atoi(cntStr)
			counts.SetAt(i, strconv.Itoa(cnt+1))
			return
		}
		if c < item[0] {
			chars.InsertAt(i, key)
			counts.InsertAt(i, "1")
			return
		}
	}
	chars.PushBack(key)
	counts.PushBack("1")
}

func PrintHistogram(text string) {
	chars := NewArray()
	counts := NewArray()
	for i := 0; i < len(text); i++ {
		c := text[i]
		if c == ' ' || c == '\n' || c == '\r' || c == '\t' {
			continue
		}
		addChar(chars, counts, c)
	}
	maxCount := 0
	for i := 0; i < counts.Length(); i++ {
		item, _ := counts.GetAt(i)
		v, _ := strconv.Atoi(item)
		if v > maxCount {
			maxCount = v
		}
	}
	for row := maxCount; row >= 1; row-- {
		for i := 0; i < counts.Length(); i++ {
			item, _ := counts.GetAt(i)
			v, _ := strconv.Atoi(item)
			if v >= row {
				fmt.Print("#")
			} else {
				fmt.Print(" ")
			}
		}
		fmt.Println()
	}
	for i := 0; i < chars.Length(); i++ {
		item, _ := chars.GetAt(i)
		fmt.Print(item)
	}
	if chars.Length() > 0 {
		fmt.Println()
	}
}
