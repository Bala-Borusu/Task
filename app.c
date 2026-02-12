#include <stdint.h>
#define MY_SRAM_ADDR 0xA0800000
// Register to enable HPM0 FPD Bridge (Low Power Domain to Full Power Domain)
#define FPD_HPM0_AFIFM_WRCTRL 0xFD360014
int main() {
// 1. Enable the AXI Bridge to the PL (Where SystemC lives)
// We write 0x1 to enable read/write channels
volatile uint32_t *bridge_ctrl = (uint32_t *)FPD_HPM0_AFIFM_WRCTRL;
// Note: In some QEMU versions this is strictly required, in others it is permissive.
// It is best practice to include it.
// Usually implies writing to the FABRIC_WIDTH or ENABLE bits.
// For simple Co-sim, just ensure we don't hang.
volatile uint32_t *ptr = (uint32_t *)MY_SRAM_ADDR;
uint32_t val = 0;
while(1) {
// This will trigger "SramAt: Write..." in your SystemC terminal
*ptr = val++;
// Small delay
for(volatile int j = 0; j < 500000; j++);
}
}
return 0;

/*
#include <stdint.h>

// Your SystemC SRAM Address
#define MY_SRAM_ADDR 0xA0800000 

// ZynqMP FPD_HPM0_AFIFM Registers (controls bridge to PL)
#define FPD_HPM0_AFIFM_WRCTRL  0xFD360014 
#define FPD_HPM0_AFIFM_RDCTRL  0xFD360000

int main() {
    // 1. Enable the AXI Bridge (HPM0 FPD)
    // Writing 0x1 sets the fabric width and enables the bridge.
    // This is often required in QEMU ZynqMP to "open the gate" to PL/SystemC.
    volatile uint32_t *hpm0_wr = (uint32_t *)FPD_HPM0_AFIFM_WRCTRL;
    volatile uint32_t *hpm0_rd = (uint32_t *)FPD_HPM0_AFIFM_RDCTRL;
    
    *hpm0_wr = 0x1;
    *hpm0_rd = 0x1;

    // 2. Access SystemC SRAM
    volatile uint32_t *ptr = (uint32_t *)MY_SRAM_ADDR;
    uint32_t val = 0;
    
    while(1) {
        // This will trigger "SramAt: Write..."
        *ptr = val++; 
        
        // Delay loop
        for(volatile int j = 0; j < 500000; j++); 
    }
    return 0;
}*/
