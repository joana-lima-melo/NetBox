CC = gcc
CFLAGS = -Wall -Wextra -g

TARGET = user
OBJS = user.o auxiliar.o auxiliar_udp.o auxiliar_tcp.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

user.o: user.c auxiliar.h
	$(CC) $(CFLAGS) -c user.c

auxiliar.o: auxiliar.c auxiliar.h
	$(CC) $(CFLAGS) -c auxiliar.c

auxiliar_udp.o: auxiliar_udp.c auxiliar.h
	$(CC) $(CFLAGS) -c auxiliar_udp.c

auxiliar_tcp.o: auxiliar_tcp.c auxiliar.h
	$(CC) $(CFLAGS) -c auxiliar_tcp.c

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean