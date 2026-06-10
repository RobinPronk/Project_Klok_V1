////////////////////////////////////////
//  lpi2c.c                           //
//  Created on: 2024-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "lpi2c.h"

// -----------------------------------------------------------------------------
// Local type definitions
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function prototypes
// -----------------------------------------------------------------------------
static bool lpi2c0_txfifo_full(void);
static bool lpi2c0_rxfifo_empty(void);

// -----------------------------------------------------------------------------
// Local variables
// -----------------------------------------------------------------------------
static volatile uint8_t *tx_buffer;
static volatile uint8_t *rx_buffer;
static volatile uint32_t tx_count = 0;
static volatile uint32_t tx_total = 0;
static volatile uint32_t rx_count = 0;
static volatile uint32_t rx_total = 0;

// -----------------------------------------------------------------------------
// Local function implementation
// -----------------------------------------------------------------------------
void lpi2c_controller_init(void){

    //Stel in op FRO_HF_DIV(HighFrequency_clock met Divider)
    MRCC0->MRCC_LPI2C0_CLKSEL = MRCC_MRCC_LPI2C0_CLKSEL_MUX(2); 

    //Zet dividerklok aan, door alles in LPI2C0_CLKDIV op 0 te zetten
    MRCC0->MRCC_LPI2C0_CLKDIV = 0;

    //de modules LPI2C en PORT3 worden aangezet
    MRCC0->MRCC_GLB_CC0_SET = MRCC_MRCC_GLB_CC0_LPI2C0(1);
    MRCC0->MRCC_GLB_CC0_SET = MRCC_MRCC_GLB_CC0_PORT0(1);

    //releasen from reset
    MRCC0->MRCC_GLB_RST0_SET = MRCC_MRCC_GLB_RST0_LPI2C0(1);
    MRCC0->MRCC_GLB_RST0_SET = MRCC_MRCC_GLB_RST0_PORT0(1);

    //LPI2C_SDA
    PORT0->PCR[16] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_MUX(2) | 
        PORT_PCR_ODE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(1);

    //LPI2C_SCL
    PORT0->PCR[17] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_MUX(2) | 
        PORT_PCR_ODE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(1);

    //Module LPI2C configureren
    LPI2C0->MCFGR1 = LPI2C_MCFGR1_PRESCALE(0);

    LPI2C0->MCFGR2 = LPI2C_MCFGR2_FILTSCL(1) | LPI2C_MCFGR2_FILTSDA(1);

    LPI2C0->MCCR0 = LPI2C_MCCR0_DATAVD(0x0F) | LPI2C_MCCR0_SETHOLD(0x1D) |
        LPI2C_MCCR0_CLKHI(0x35) | LPI2C_MCCR0_CLKLO(0x3E);

    LPI2C0->MCFGR1 |= LPI2C_MCFGR1_AUTOSTOP(1);

    LPI2C0->MCR = LPI2C_MCR_MEN(1);

    //Interrupts voor LPI2C aanzetten
    NVIC_SetPriority(LPI2C0_IRQn, 3);
    NVIC_ClearPendingIRQ(LPI2C0_IRQn);
    NVIC_EnableIRQ(LPI2C0_IRQn);

    __enable_irq();
}

/*!
 * \brief Checks if the LPI2C controller is busy
 *
 * This function checks Bus Busy Flag and the Controller Busy Flag in the
 * Controller Status register (MSR). If one of both is set, the controller is
 * busy and the function returns true.
 *
 * \return true if the controller is busy, false otherwise
 */
bool lpi2c_busy(void){
    
    return(LPI2C0->MSR & (LPI2C_MSR_BBF_MASK | LPI2C_MSR_MBF_MASK)) !=0;

}

void lpi2c_write(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len){

    // Wait as long as bus or controller is busy or timeout
    uint32_t timeout = 1000000;
    while(lpi2c_busy() && --timeout > 0)
    {}

    //Alle vlaggen resetten die zijn gezet
    LPI2C0->MSR = LPI2C_MSR_STF_MASK | LPI2C_MSR_DMF_MASK | LPI2C_MSR_PLTF_MASK |
        LPI2C_MSR_FEF_MASK | LPI2C_MSR_ALF_MASK | LPI2C_MSR_NDF_MASK | LPI2C_MSR_SDF_MASK | LPI2C_MSR_EPF_MASK;
    
    //reset FIFO
    //LPI2C0->MCR |= LPI2C_MCR_RTF(1) | LPI2C_MCR_RRF(1);

    //timeout?
    if(timeout == 0){
        tx_count = tx_total;

        //generate STOPcondition on I2C-bus (010b)
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

        return;
    }

    //geen timeout:
    //transmit FIFO vullen
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA(dev_address << 1);
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(reg);

    if(len >= 1){
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(p[0]);
    }

    if(len >= 2){
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(p[1]);
    }

    if(len >= 3){
        tx_count = 2;
        tx_total = len;
        tx_buffer = p;

        //enable transmit interrupt
        LPI2C0->MIER = LPI2C_MIER_TDIE(1);
    }
}

void lpi2c_write_polling(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len)
{
    // Wait as long as bus or controller is busy or timeout
    uint32_t timeout = 1000000;
    while(lpi2c_busy() && --timeout > 0)
    {}

    // Clear all status flags
    LPI2C0->MSR = LPI2C_MSR_STF_MASK | LPI2C_MSR_DMF_MASK |
        LPI2C_MSR_PLTF_MASK | LPI2C_MSR_FEF_MASK | LPI2C_MSR_ALF_MASK |
        LPI2C_MSR_NDF_MASK | LPI2C_MSR_SDF_MASK | LPI2C_MSR_EPF_MASK;

    // Timeout?
    if(timeout == 0)
    {
        // Command: 010b - Generate Stop condition on I2C bus
        // Data   : n.a.
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

        return;
    }

    // Note. Four words can be written to the MTDR register, because of the
    //       four word transmit FIFO (8-bit transmit data + 3-bit command).
    //       If more must be written, use the function lpi2c_txfifo_full()
    //       after four words to wait until the FIFO is not full anymore.

    // Command: 100b - Generate (repeated) Start on the I2C bus and transmit
    //          the address in DATA[7:0]
    // Data   : Slave address + w
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA(dev_address << 1);

    // Command: 000b - Transmit the value in DATA[7:0]
    // Data   : index low byte
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(reg);

    for(uint32_t i=0; i<len; ++i)
    {
        // Wait while transmit fifo full or timeout
        timeout = 1000000;
        while(lpi2c0_txfifo_full() && --timeout > 0)
        {}

        // Timeout?
        if(timeout == 0)
        {
            // Command: 010b - Generate Stop condition on I2C bus
            // Data   : n.a.
            LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

            return;
        }

        // Command: 000b - Transmit the value in DATA[7:0]
        // Data   : data
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(p[i]);
    }

    // Wait while transmit fifo full or timeout
    timeout = 1000000;
    while(lpi2c0_txfifo_full() && --timeout > 0)
    {}

    // Command: 010b - Generate Stop condition on I2C bus
    // Data   : n.a.
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);
}

void lpi2c_read(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len){
    //wachten tot lpi2c != busy or timeout
    uint32_t timeout = 1000000;
    while(lpi2c_busy() && --timeout > 0){}

    //alle vlaggen die gezet zijn, resetten
    LPI2C0->MSR = LPI2C_MSR_STF_MASK | LPI2C_MSR_DMF_MASK | LPI2C_MSR_PLTF_MASK |
        LPI2C_MSR_FEF_MASK | LPI2C_MSR_ALF_MASK | LPI2C_MSR_NDF_MASK | LPI2C_MSR_SDF_MASK | LPI2C_MSR_EPF_MASK;
    
    //timeout?
    if(timeout == 0){

        rx_count = rx_total;

        //stopconditie sturen (0b010)
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

        return;
    }

    //geen timeout:
    //vul transmit FIFO
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA(dev_address << 1);
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(reg);
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA((dev_address << 1) | 1);
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b001) | LPI2C_MTDR_DATA(len-1);

    rx_count = 0;
    rx_total = len;
    rx_buffer = p;

    //receive interrupts aanzetten
    LPI2C0->MIER |= LPI2C_MIER_RDIE(1);
    
}

void lpi2c_read_polling(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len)
{
    // Wait as long as bus or controller is busy or timeout
    uint32_t timeout = 1000000;
    while(lpi2c_busy() && --timeout > 0)
    {}

    // Clear all status flags
    LPI2C0->MSR = LPI2C_MSR_STF_MASK | LPI2C_MSR_DMF_MASK |
        LPI2C_MSR_PLTF_MASK | LPI2C_MSR_FEF_MASK | LPI2C_MSR_ALF_MASK |
        LPI2C_MSR_NDF_MASK | LPI2C_MSR_SDF_MASK | LPI2C_MSR_EPF_MASK;

    // Timeout?
    if(timeout == 0)
    {
        // Command: 010b - Generate Stop condition on I2C bus
        // Data   : n.a.
        LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

        return;
    }

    // Note. Four words can be written to the MTDR register, because of the
    //       four word transmit FIFO (8-bit transmit data + 3-bit command).
    //       If more must be written, use the function lpi2c_txfifo_full()
    //       after four words to wait until the FIFO is not full anymore.

    // Command: 100b - Generate (repeated) Start on the I2C bus and transmit
    //          the address in DATA[7:0]
    // Data   : Slave address + w
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA(dev_address << 1);

    // Command: 000b - Transmit the value in DATA[7:0]
    // Data   : index low byte
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) | LPI2C_MTDR_DATA(reg);

    // Command: 100b - Generate (repeated) Start on the I2C bus and transmit
    //          the address in DATA[7:0]
    // Data   : Slave address + r
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b100) | LPI2C_MTDR_DATA((dev_address << 1) | 1);

    // Command: 001b - Receive (DATA[7:0] + 1) bytes. DATA[7:0] is used as a
    //          byte counter.
    // Data   : count
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b001) | LPI2C_MTDR_DATA(len - 1);

    // Receive the data
    for(uint32_t i=0; i<len; ++i)
    {
        // Wait while the RXFIFO is empty or timeout
        timeout = 1000000;
        while(lpi2c0_rxfifo_empty() && --timeout > 0)
        {}

        // Timeout?
        if(timeout == 0)
        {
            // Command: 010b - Generate Stop condition on I2C bus
            // Data   : n.a.
            LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);

            return;
        }

        // Read the data
        p[i] = (uint8_t)LPI2C0->MRDR;
    }

    // Wait while transmit fifo full or timeout
    timeout = 1000000;
    while(lpi2c0_txfifo_full() && --timeout > 0)
    {}

    // Command: 010b - Generate Stop condition on I2C bus
    // Data   : n.a.
    LPI2C0->MTDR = LPI2C_MTDR_CMD(0b010);
}

inline bool lpi2c0_txfifo_full(void)
{
    uint32_t n = (LPI2C0->MFSR & LPI2C_MFSR_TXCOUNT_MASK) >> LPI2C_MFSR_TXCOUNT_SHIFT;

    // See reference manual section 36.2.2 Features (NXP, 2024)
    //
    // Command and transmit FIFO of 4 words (8-bit transmit data + 3-bit command)
    return n == 4;
}

inline bool lpi2c0_rxfifo_empty(void)
{
    uint32_t n = (LPI2C0->MFSR & LPI2C_MFSR_RXCOUNT_MASK) >> LPI2C_MFSR_RXCOUNT_SHIFT;

    return n == 0;
}

void LPI2C0_IRQHandler(void)
{
    NVIC_ClearPendingIRQ(LPI2C0_IRQn);

    // TX data gevraagd?
    if((LPI2C0->MSR & LPI2C_MSR_TDF_MASK) != 0)
    {
        if(tx_count < tx_total)
        {
            // Volgende byte in FIFO laden
            LPI2C0->MTDR = LPI2C_MTDR_CMD(0b000) |
                LPI2C_MTDR_DATA(tx_buffer[tx_count]);
            tx_count++;
        }
        else
        {
            // Alle bytes verstuurd, TX interrupt uitzetten
            LPI2C0->MIER &= ~LPI2C_MIER_TDIE(1);
        }
    }

    // RX data beschikbaar?
    if((LPI2C0->MSR & LPI2C_MSR_RDF_MASK) != 0)
    {
        if(rx_count < rx_total)
        {
            rx_buffer[rx_count] = (uint8_t)LPI2C0->MRDR;
            rx_count++;
        }

        if(rx_count >= rx_total)
        {
            // Alle bytes ontvangen, RX interrupt uitzetten
            LPI2C0->MIER &= ~LPI2C_MIER_RDIE(1);
        }
    }
}