all:
	gcc main.c -o my_morse

clean:
	rm -f my_morse encoded.txt decoded.txt