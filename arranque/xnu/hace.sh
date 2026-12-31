set -e
Z="python3 -m ziglang"; O=$1; shift
$Z cc -target arm-freestanding-eabi -mcpu=cortex_a53 -c "$@" -o ida$O.o ida32.S
$Z cc -target arm-freestanding-eabi -mcpu=cortex_a53 -nostdlib -Wl,-T,32.ld -Wl,--entry=viaje -o ida$O.elf ida$O.o
$Z objcopy -O binary -j .text ida$O.elf ida$O.bin
F="-target aarch64-freestanding-none -mcpu=cortex_a53-neon-fp_armv8-crypto-sha2-aes+strict_align -Os -ffreestanding -fno-builtin -fno-sanitize=all"
$Z cc $F -c "$@" -o entra$O.o entra64.S; $Z cc $F -c "$@" -o nuc$O.o nucleo64.c
$Z cc $F -nostdlib -Wl,-T,64.ld -Wl,--entry=entra -o n64$O.elf entra$O.o nuc$O.o
$Z objcopy -O binary n64$O.elf n64$O.bin; ls -l ida$O.bin n64$O.bin
