package main

import "strconv"

// Задание 3 (вариант 6): черепахи.
// Черепаха говорит правду, только если a + b = N - 1; тогда её позиция равна a.
// Правдивые черепахи стоят на разных позициях, поэтому считаем различные a
// через множество из задания 2.

type Statement struct {
	Ahead, Behind int
}

func MaxTruthfulTurtles(statements []Statement) int {
	n := len(statements)
	positions := NewSet()
	truthful := 0
	for _, st := range statements {
		if st.Ahead >= 0 && st.Behind >= 0 && st.Ahead+st.Behind == n-1 {
			if positions.Add(strconv.Itoa(st.Ahead)) {
				truthful++
			}
		}
	}
	return truthful
}
