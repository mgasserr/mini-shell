all:
	g++ command.cc tokenizer.cc -o myshell
clean:
	rm -f myshell