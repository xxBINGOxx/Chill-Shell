CC = gcc
CFLAGS = -Wall -g

Chill-Shell: shell.c
	$(CC) $(CFLAGS) -o Chill-Shell shell.c -lreadline

clean:
	rm -f Chill-Shell