/* 
 * File:   main.c
 * Author: I66951
 *
 * Created on May 22, 2024, 12:19 PM
 */



#include <stdio.h>
#include <stdlib.h>
#include <xc.h>


void setup_pmu();

/**************************************************/
/**************************************************/
#define mEnable_pmu()        {setup_pmu();HPCCON = 0x8000;}
#define mDisable_pmu()         {HPCCON = 0;}
#define mGet_pmu_Count()       {HPCCNTL0}
/**************************************************/
/**************************************************/
/*
 * 
 */
int main(int argc, char** argv) {
    mEnable_pmu();
    Nop();
    Nop();
    Nop();
    Nop();
    mDisable_pmu();
    uint32_t count = mGet_pmu_Count();
    while(1);
    return (EXIT_SUCCESS);
}




/**
 * @breif : Function to setup PMU
 * HPSELybits.SELECTx functionality counts are stored in HPCCNTL/Hx SFRs.
 */
void setup_pmu(){
    HPCCONbits.ON = 0;                  // Turn-off PMU
    HPCCONbits.CLR = 1;                 // Clear PMU
    HPSEL0bits.SELECT0 = 1;             // Set PMU to capture clock cycles  
//    HPSEL0bits.SELECT1 = 2;             // Set PMU to capture instruction fetched
//    HPSEL0bits.SELECT2 = 12;             // Set PMU to capture cpu_to_pmu_signals.f_stage.interrupt_latency_cnt_en
//    HPSEL0bits.SELECT3 = 13;             // Set PMU to capture  cpu_to_pmu_signals.f_stage.pmem_rd_stall
}


void __attribute__((interrupt)) _DefaultInterrupt(){
    while(1);
}