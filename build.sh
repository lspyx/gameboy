mkdir -p build
SOURCES="cpu.c main.c memory.c instruction.c"
gcc -std=c23 -fno-omit-frame-pointer -Wall -Werror -Wpedantic ${SOURCES} -O0 -ggdb -fsanitize=address -o build/dmg-debug &
gcc -std=c23 -fno-omit-frame-pointer -Wall -Werror -Wpedantic ${SOURCES} -O3 -DNDEBUG -o build/dmg &
wait
