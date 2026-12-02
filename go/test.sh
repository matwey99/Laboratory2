#!/bin/bash
# Контрольный пример ЛР2 для студента №12 (варианты: 2, 6, 6, 3, 3, 2, 2).

DBMS=./dbms
DATA=test.data

if [ ! -x "$DBMS" ]; then
    echo "Сначала соберите проект: make" >&2
    exit 1
fi

rm -f "$DATA"

run() {
    echo "\$ $DBMS --file $DATA --query '$1'"
    $DBMS --file "$DATA" --query "$1"
    echo
}

runin() {
    echo "\$ printf '$1' | $DBMS --file $DATA --query '$2'"
    printf '%b' "$1" | $DBMS --file "$DATA" --query "$2"
    echo
}

section() {
    echo "============================================================"
    echo "$1"
    echo "============================================================"
    echo
}

section "Задание 1. Логическое выражение (стек, вариант 2)"
run "LOGIC 1&!0|1"
run "LOGIC (1^1)&0"
run "LOGIC !(1|0)^1"
run "LOGIC 1&&1"

section "Задание 2. АТД Множество"
run "SETADD myset 4"
run "SETADD myset 10"
run "SETADD myset 4"
run "SET_AT myset 10"
run "SETDEL myset 10"
run "SET_AT myset 10"
run "PRINT myset"

section "Задание 3. Черепахи (вариант 6)"
runin "5\n0 4\n1 3\n2 2\n3 1\n4 0\n" "TURTLES"
runin "3\n2 0\n0 2\n2 2\n" "TURTLES"

section "Задание 4. Гистограмма (вариант 6)"
run "HIST Hello, world!"

section "Задание 5. АВЛ-сбалансированность (вариант 3)"
runin "7 3 2 1 9 5 4 6 8 0\n" "AVL"

section "Задание 6.1. Хеш-таблица: цепочки и кукушка (вариант 2)"
run "HCREATE hchain chain"
run "HCREATE hcuck cuckoo"
run "HSET hchain 523456795 v523456795"
run "HSET hcuck 523456795 v523456795"
run "HSET hchain 523456795 other"
run "HGET hcuck 523456795"
run "HGET hcuck 999"
run "HDEL hcuck 523456795"
run "HGET hcuck 523456795"
run "PRINT hchain"
run "HASHBENCH chain 10000"
run "HASHBENCH cuckoo 10000"

section "Задание 6.2. Римские цифры через хеш-таблицу (вариант 3)"
run "ROMAN romans 3749"
run "ROMAN romans 1994"
run "ROMAN romans 3749"
run "PRINT romans"

section "Задание 7. LFU кэш (вариант 2)"
runin "2 7\nSET 1 10\nSET 2 20\nGET 1\nGET 1\nGET 2\nSET 3 30\nGET 2\n" "LFU"
runin "3 10\nSET 5 7\nSET 4 6\nSET 3 5\nSET 2 4\nSET 1 3\nGET 1\nGET 2\nGET 3\nGET 4\nGET 5\n" "LFU"

section "Содержимое файла данных"
cat "$DATA"
