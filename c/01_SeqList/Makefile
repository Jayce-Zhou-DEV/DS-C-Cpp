CC     := gcc
CFLAGS := -Wall -Wextra -g
BUILD  := build
NAME   := SeqList_Test
SRCS   := SeqList.c SeqList_Test.c

all: $(BUILD)/$(NAME).exe

$(BUILD)/$(NAME).exe: $(SRCS)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRCS) -o $@

run: all
	./$(BUILD)/$(NAME).exe

clean:
	rm -rf $(BUILD)

.PHONY: all run clean