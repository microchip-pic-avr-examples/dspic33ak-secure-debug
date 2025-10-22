/* 
 * File:   main.h
 * Author: I66951
 *
 * Created on August 16, 2024, 5:29 PM
 */

#ifndef MAIN_H
#define	MAIN_H

void UARTInit();
void NVM_modify();
void setup_pmu();

/**************************************************/
/**************************************************/
#define MIPS_200                (1)
#define mEnable_pmu()        {setup_pmu();HPCCON = 0x8000;}
#define mDisable_pmu()         {HPCCON = 0;}
#define mGet_pmu_Count()       {HPCCNTL0}
/**************************************************/
/**************************************************/

#define mIRT_PER_FLAG_PTR        (0x80B000)
#define mIRT_PER_FLAG        (0x1A1A2B2B)
#define mIRT_REGION       (0x80A000)


#define mSUCCESSFUL_AUTH_CODE     0xABCD1111
#define mINVALID_KEY_CODE         0x55556789

void nvm_page_erase(uint32_t address);
void nvm_word_write(uint32_t address, uint32_t data1, uint32_t data2, uint32_t data3, uint32_t data4);
void clock_initialize();
void spi_send(uint32_t data);
void spi1_setup();
void spi_clock_initialize();
void setup_pmu();
void set_debug_persistant_flag();
void clear_debug_persistant_flag();
uint8_t check_debug_persistant_flag();
void irt_main();

#endif	/* MAIN_H */

