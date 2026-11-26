BUILDDIR = "build"

TARGET = 9oclock
SRC = main.c
OBJS := $(SRC:%.c=$(BUILDDIR)/%.o)
CFLAGS = -Wall -Wextra -g


9oclock: $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

$(BUILDDIR)/%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
