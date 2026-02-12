#!/bin/bash
# -------------------------------
# SystemC + QEMU Cosim Launcher
# -------------------------------

# Paths
QEMU_BIN="$HOME/Qemu/qemu/build/aarch64-softmmu/qemu-system-aarch64"
DTB="$HOME/Qemu/qemu-devicetrees/LATEST/MULTI_ARCH/zcu102-arm.cosim.no_pmu.dtb"
ELF="$PWD/app.elf"
QEMU_DIR="$PWD/qemu-tmp"

# Create temporary QEMU machine path
mkdir -p "$QEMU_DIR"

# Terminal 1: Launch QEMU
gnome-terminal -- bash -c "
echo 'Launching QEMU...';
$QEMU_BIN \
    -M arm-generic-fdt \
    -nographic \
    -dtb $DTB \
    -device loader,file=$ELF,cpu-num=0 \
    -machine-path $QEMU_DIR \
    -sync-quantum 10000;
echo 'QEMU exited'; 
exec bash
" &

# Small delay to allow QEMU to initialize
sleep 2

# Terminal 2: Launch SystemC zynqmp_demo
gnome-terminal -- bash -c "
echo 'Launching SystemC zynqmp_demo...';
$PWD/zynqmp_demo unix:$QEMU_DIR/qemu-rport-_amba@0_cosim@0 10000;
echo 'zynqmp_demo exited';
exec bash
"

echo "Cosim launcher executed. Check the two terminals."

