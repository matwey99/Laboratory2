package main

import "errors"

// Задание 1 (вариант 2): логическое выражение.
// Перевод в обратную польскую запись (стек операторов из ЛР1) и вычисление на стеке.

var errMalformed = errors.New("malformed expression")

func precedence(op string) int {
	switch op {
	case "!":
		return 3
	case "&":
		return 2
	}
	return 1 // | и ^
}

func toRPN(expr string) ([]string, error) {
	ops := NewStack()
	var output []string
	for _, c := range expr {
		if c == ' ' || c == '\t' {
			continue
		}
		tok := string(c)
		switch {
		case c == '0' || c == '1':
			output = append(output, tok)
		case c == '(' || c == '!':
			ops.Push(tok)
		case c == ')':
			found := false
			for {
				top, ok := ops.Pop()
				if !ok {
					break
				}
				if top == "(" {
					found = true
					break
				}
				output = append(output, top)
			}
			if !found {
				return nil, errors.New("unbalanced ')'")
			}
		case c == '&' || c == '|' || c == '^':
			for {
				top, ok := ops.Peek()
				if !ok || top == "(" || precedence(top) < precedence(tok) {
					break
				}
				ops.Pop()
				output = append(output, top)
			}
			ops.Push(tok)
		default:
			return nil, errors.New("bad character '" + tok + "'")
		}
	}
	for {
		top, ok := ops.Pop()
		if !ok {
			break
		}
		if top == "(" {
			return nil, errors.New("unbalanced '('")
		}
		output = append(output, top)
	}
	return output, nil
}

func evalRPN(rpn []string) (int, error) {
	vals := NewStack()
	for _, tok := range rpn {
		switch tok {
		case "0", "1":
			vals.Push(tok)
		case "!":
			a, ok := vals.Pop()
			if !ok {
				return 0, errMalformed
			}
			if a == "1" {
				vals.Push("0")
			} else {
				vals.Push("1")
			}
		default:
			b, okB := vals.Pop()
			a, okA := vals.Pop()
			if !okA || !okB {
				return 0, errMalformed
			}
			x, y := a == "1", b == "1"
			var r bool
			switch tok {
			case "&":
				r = x && y
			case "|":
				r = x || y
			default:
				r = x != y
			}
			if r {
				vals.Push("1")
			} else {
				vals.Push("0")
			}
		}
	}
	res, ok := vals.Pop()
	if !ok {
		return 0, errMalformed
	}
	if _, extra := vals.Pop(); extra {
		return 0, errMalformed
	}
	if res == "1" {
		return 1, nil
	}
	return 0, nil
}

// EvaluateLogic возвращает значение выражения (0 или 1) либо ошибку записи.
func EvaluateLogic(expr string) (int, error) {
	rpn, err := toRPN(expr)
	if err != nil {
		return 0, err
	}
	return evalRPN(rpn)
}
