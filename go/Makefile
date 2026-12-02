all: dbms

dbms: $(wildcard *.go) go.mod
	go build -o dbms .

test: dbms
	./test.sh

clean:
	rm -f dbms test.data

.PHONY: all test clean
