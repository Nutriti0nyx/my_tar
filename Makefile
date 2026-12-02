re: fclean all

all: my_tar.c tarBlocks.c tarFlags.c tarTools.c tarWriter.c
	@gcc -Wall -Wextra -Werror tarErrorWriter.c -g -fsanitize=address -o my_tar my_tar.c tarBlocks.c tarFlags.c tarTools.c tarWriter.c tarExtra.c

fclean:
	@rm -f my_tar

.PHONY: fclean

flags:
