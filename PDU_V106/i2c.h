/*
|-----------------------------------------
|   I2C.H - defines for I2C.C
|-----------------------------------------
*/

// *** Global Values ***
// Values defined here are owned by I2C.C module and
// are "extern" to other modules.
//
#ifdef  I2C_C
  #define   _EXTRN_          // inside I2C.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif



/*** Globals used by I2C Routines ***/
_EXTRN_  BYTE   i2c_ndata;        // Number of Data BYTES to transfer
_EXTRN_  BYTE   i2c_naddr;        // NUmber of Address BYTES to send before Data Transfer
_EXTRN_  BYTE   i2c_mode;         // 0=Write mode, 1=read mode
   #define  I2C_WR_MODE    0    
   #define  I2C_RD_MODE    1
_EXTRN_  BYTE   i2c_saddr;        // Slave Address
_EXTRN_  BYTE   i2c_addr0;        // First Address byte to send
_EXTRN_  BYTE   i2c_addr1;        // Second Address byte to send
_EXTRN_  BYTE   i2c_bcnt;         // Byte Count transferred so far
_EXTRN_  BYTE   *i2c_dbuf_ptr;    // Ptr to data buffer to transfer
_EXTRN_  BYTE   i2c_err;          // Error Code, 0=successful, else status code where failure occurred
_EXTRN_  SID    i2c_busy_sid;     // Semaphore i2c busy
_EXTRN_  BYTE   i2c_dbuf[16];     // default transfer buffer

//
//  ez80F91 I2C Register Defines
//
//  I2C_CTL  
//
#define  I2C_IEN     0x80         // 1=Interrupts Enabled
#define  I2C_ENAB    0x40         // 1=I2C bus enabled, 0=disabled
#define  I2C_STA     0x20         // 1=initiate Master Mode Start
#define  I2C_STP     0x10         // 1=initiate Master Mode Stop
#define  I2C_IFLG    0x08         // Interrupt Flag, 1=Interrupt Active
                                  //                 0=advance to next state
#define  I2C_AAK     0x04         // 1=send ACK after next data byte,  0=send NACK after next data byte

//  I2C_SR
//
#define  I2C_BUSERR_00                 0x00    // Bus Error
#define  I2C_START_08                  0x08    // Start condition transmitted
#define  I2C_REPSTART_10               0x10    // Repeated Start condition transmitted
#define  I2C_TXADDR_WR_ACK_18          0x18    // Addr+WR sent, ACK rcvd 
#define  I2C_TXADDR_WR_NACK_20         0x20    // Addr+WR sent, NACK rcvd
#define  I2C_TXDATA_ACK_28             0x28    // Data send, ACK rcvd (master)
#define  I2C_TXDATA_NACK_30            0x30    // Data send, NACK rcvd (master)
#define  I2C_ARB_LOST_38               0x38    // Arbitration lost in Addr or Data byte
#define  I2C_TXADDR_RD_ACK_40          0x40    // Addr+RD sent, ACK rcvd
#define  I2C_TXADDR_RD_NACK_48         0x48    // Addr+RD sent, NACK rcvd
#define  I2C_RXDATA_ACK_50             0x50    // Data rcvd, ACK sent (master mode)
#define  I2C_RXDATA_NACK_58            0x58    // Data rcvd, NACK sent (master mode)
#define  I2C_RXADDR_WR_ACK_60          0x60    // SlaveAddr+WR rcvd, ACK sent
#define  I2C_RXADDR_WR_ACK_ARB_68      0x68    // SlaveAddr+WR rcvd, ACK sent, Master Arbitration lost
#define  I2C_RXGENADDR_ACK_70          0x70    // General Call Addr rcvd, ACK sent
#define  I2C_RXGENADDR_ACK_ARB_78      0x78    // General Call Addr rcvd, ACK sent, Master Arb Lost
#define  I2C_SL_RXDATA_ACK_80          0x80    // Slave mode data rcvd, ACK sent
#define  I2C_SL_RXDATA_NACK_88         0x88    // Slave mode data rcvd, NACK sent
#define  I2C_GEN_RXDATA_ACK_90         0x90    // General Call data rcvd, ACK sent
#define  I2C_GEN_RXDATA_NACK_98        0x98    // General Call data rcvd, NACK sent
#define  I2C_RXSTOP_A0                 0xA0    // Stop or Repeat Start in Slave mode
#define  I2C_RXADDR_RD_ACK_A8          0xA8    // SlaveAddr+RD rcvd, ACK sent
#define  I2C_RXADDR_RD_ACK_ARB_B0      0xB0    // SlaveAddr+RD rcvd, ACK sent, Master Arb Lost
#define  I2C_SL_TXDATA_ACK_B8          0xB8    // Slave Mode data sent, ACK rcvd
#define  I2C_SL_TXDATA_NACK_C0         0xC0    // Slave Mode data sent, NACK rcvd
#define  I2C_SL_TXLASTDATA_ACK_C8      0xC8    // Last Slave Mode data sent, ACK rcvd
#define  I2C_TXADDR2_WR_ACK_D0         0xD0    // 2nd Addr Byte +WR sent, ACK rcvd
#define  I2C_TXADDR2_WR_NACK_D8        0xD8    // 2nd Addr Byte +WR sent, NACK rcvd
#define  I2C_IDLE_F8                   0xF8    // No relavent status (IFLG =0)



//
//  LM75 Digital Temperature Sensor Defines
//
#define  LM75_SADDR       0x90      // LM75 Slave Address (A2=A1=A0 = GND)
#define  LM75_TEMP_REG    0x00      // Temp Register select (16-bit, left justified, 0.5 DegC Resolution)
#define  LM75_CFG_REG     0x01      // Config Register select (8-bit)
  #define  LM75_CFG_SHUTDOWN    0x01      // bit 0 = Shutdown (1=shutdown)
  #define  LM75_CFG_OS_MODE     0x02      // bit 1 = OS Mode (0=Comparator, 1=interrupt)
  #define  LM75_CFG_OS_POL      0x04      // bit 2 = OS Polarity (0=active low, 1=active high)
  #define  LM75_CFG_NFAULT_1    0x00      // bit 4,3 = # of fault:  1 fault 
  #define  LM75_CFG_NFAULT_2    0x08      // bit 4,3 = # of fault:  2 faults
  #define  LM75_CFG_NFAULT_4    0x10      // bit 4,3 = # of fault:  4 faults
  #define  LM75_CFG_NFAULT_6    0x18      // bit 4,3 = # of fault:  6 faults
#define  LM75_THYST_REG   0x02      // T Hyst Register select (16-bit, left justified, 0.5 Deg Res)
#define  LM75_TOS_REG     0x03      // Tos Set Point register select (16-bit, left justified, 0.5 Deg Res)



/*** I2C Function Prototypes ***/
int  lm75_get_temp(void);
void i2c_init(void);
BYTE i2c_xfer(void);
void i2c_isr(void);


#undef  _EXTRN_

//
// end i2c.h
//
