CC = gcc
CFLAGS = -Wall -Wextra -g

TARGET = user
OBJS = user.o auxiliar.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

user.o: user.c auxiliar.h
	$(CC) $(CFLAGS) -c user.c

auxiliar.o: auxiliar.c auxiliar.h
	$(CC) $(CFLAGS) -c auxiliar.c

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean