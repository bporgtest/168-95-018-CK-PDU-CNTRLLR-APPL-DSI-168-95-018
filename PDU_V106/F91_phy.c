/*
 * Copyright 2004, ZiLOG Inc.
 * All Rights Reserved
 *
 * This is UNPUBLISHED PROPRIETARY SOURCE CODE of ZiLOG Inc., and might
 * contain proprietary, confidential and trade secret information of
 * ZiLOG, our partners and parties from which this code has been licensed.
 *
 * The contents of this file may not be disclosed to third parties, copied or
 * duplicated in any form, in whole or in part, without the prior written
 * permission of ZiLOG Inc.
 */

//--------------------------------------------------------------------------------
//
//  Modified 4/16/05 to support delayed connection status.
//  If Ethernet is not connected at the time the system is first
//  initialized, then the PhyInit() routine cannot setup the EMAC_CFG1
//  register (10/100mbit, FD/HD etc).
//
//  If at a later time the cable is attached, then a call to
//  Is_Ethernet_Connected() will determine the connection status
//  and adjust accordingly.
//
//  The user application should periodically call Is_Ethernet_Connected() to
//  support this action.
//
//--------------------------------------------------------------------------------


#include <network.h>
#include <kernel.h>
#include "F91_emac.h"

#ifdef EVB_F91_MINI
    #include "KS8721_phy.h"
#else
    #include "AMD79C874_phy.h"
#endif

void set_emac_cfg1(WORD phy_data);
WORD phy_link_type = 0;  /* remember last known link type */
int chk_break(void);


#define  SHW_REG_DATA    0    //1=show register debug data


SYSCALL PhyInit( void )
{
    WORD            phy_data;
    WORD            i;
    BOOL            Auto;

#if SHW_REG_DATA
  #ifdef EVB_F91_MINI
      kprintf("PhyInit: KS8721\n");
  #else
      kprintf("PhyInit: AMD79C874\n");
  #endif
#endif
    /*
     * Configure Phy address on the F91
     */
    EMAC_FIAD = PHY_ADDRESS;

#if SHW_REG_DATA
//  read_phy_reg(PHY_ID1_REG, &phy_data );
//  kprintf( "ID1 = %x\n", phy_data );
//  read_phy_reg(PHY_ID2_REG, &phy_data );
//  kprintf( "ID2 = %x\n", phy_data );
#endif

    // check if phy detected
    if (read_phy_reg(PHY_ID1_REG, &phy_data) != OK )
        return(PEMAC_PHYREAD_ERROR);
    else {
    if (phy_data != PHY_ID1)
        return(PEMAC_PHY_NOT_FOUND);
    }
    if (read_phy_reg(PHY_ID2_REG, &phy_data) != OK )
        return(PEMAC_PHYREAD_ERROR);
    else {
    if (phy_data != PHY_ID2)
        return(PEMAC_PHY_NOT_FOUND);
    }

    /*
     * Re-initialize the Phy controller
     */
    write_phy_reg(PHY_CREG, PHY_RST);
    sleep100(10);

    kprintf( "Attempting to establish Ethernet connection" );

    read_phy_reg( PHY_SREG, &phy_data );
    if( phy_data & PHY_CAN_AUTO_NEG ) {
        phy_data = PHY_RESTART_AUTO_NEG | PHY_AUTO_NEG_ENABLE;
        Auto = TRUE;
    }
    else {
        phy_data = 0;
        Auto = FALSE;
        EMAC_CFG1 = PADEN | CRCEN;
    }

    /*
     * Set desired link capabilities
     */
    switch( F91_emac_config.mode ) {
        case( F91_AUTO ):
            if( Auto ) {
                write_phy_reg(PHY_ANEG_ADV_REG,
                      PHY_ANEG_100_FD
                    | PHY_ANEG_100_HD
                    | PHY_ANEG_10_FD
                    | PHY_ANEG_10_HD
                    | PHY_ANEG_802_3 );
            }
            else {
                kprintf( "\nHW modifications required to enable Auto-Negotiation\n" );
            }
            break;

        case( F91_100_FD ):
            phy_data |= PHY_100BT | PHY_FULLD;
            write_phy_reg(PHY_ANEG_ADV_REG,
                  PHY_ANEG_100_FD
                | PHY_ANEG_100_HD
                | PHY_ANEG_10_FD
                | PHY_ANEG_10_HD
                | PHY_ANEG_802_3 );
            break;

        case( F91_100_HD ):
            phy_data |= PHY_100BT | PHY_HALFD;
            write_phy_reg(PHY_ANEG_ADV_REG,
                  PHY_ANEG_100_HD
                | PHY_ANEG_10_FD
                | PHY_ANEG_10_HD
                | PHY_ANEG_802_3 );
            break;

        case( F91_10_FD ):
            phy_data |= PHY_10BT | PHY_FULLD;
            write_phy_reg(PHY_ANEG_ADV_REG,
                  PHY_ANEG_10_FD
                | PHY_ANEG_10_HD
                | PHY_ANEG_802_3 );
            break;

        case( F91_10_HD ):
        default:
            phy_data |= PHY_10BT | PHY_HALFD;
            write_phy_reg(PHY_ANEG_ADV_REG,
                  PHY_ANEG_10_HD
                | PHY_ANEG_802_3 );
            break;

    }
    write_phy_reg(PHY_CREG, phy_data);

    /*
     * Wait for a link to be established
     */
    read_phy_reg( PHY_SREG, &phy_data );
//    i = 50;  /* 5.0 second timeout */
    i = 100;   /* 10.0 second timeout - seems to work better for slow switches? */
    while( !(phy_data & (PHY_AUTO_NEG_COMPLETE | PHY_LINK_ESTABLISHED)) ) {
        if( i==0 ) {
           kprintf( "\nUnable to establish Ethernet Connection\n" );
           break;
        }
        sleep100(10);  /* 100msec */
        read_phy_reg( PHY_SREG, &phy_data );
        i--;
        if( i%10 == 0 ) {
           kprintf( "." );
            /* allow operator to abort scan */
            if(chk_break())
                i=0;
        }
    }
#if SHW_REG_DATA
    kprintf("\n SREG:%04x ", phy_data);
#endif

    if( phy_data & PHY_LINK_ESTABLISHED ) {
        #ifdef EVB_F91_MINI
            // Read the Micrel 100BaseTx Control register to determine link settings
            read_phy_reg( PHY_TX_CONTROL, &phy_data );
        #else
            // Read the AMD diagnostics register to determine link settings
            read_phy_reg( PHY_DIAG_REG, &phy_data );
        #endif
            phy_data &= PHY_MODE_MASK;  /* we only care about link mode bits */
            set_emac_cfg1(phy_data);
            phy_link_type = phy_data;   /* remember state */
        kprintf( "Link established\n" );
    }
    return( OK );
}


BOOL
Is_Ethernet_Connected( void )
{
    WORD    phy_data;
    BOOL    Status;
    BYTE    retry_cnt;     

    /*
     * Read the Phy status register to determine if there is a physical connection.
     */
    retry_cnt = 3;
    while(retry_cnt){
        /* Sometimes this read returns what appears to be bogus data 
         |  (possibly due to bad read?).   Therefore we will try 3x
         |  here.  If three reads in a row return "not connected",
         |  then accept it as true.
         */
        if( (read_phy_reg(PHY_SREG, &phy_data) == OK) 
           && (phy_data & PHY_LINK_ESTABLISHED)) {
#if SHW_REG_DATA
            if(phy_link_type == 0)
                kprintf("\n SREG:%04x", phy_data);
#endif

            Status = TRUE;
            /* here we check that link type is same */
            #ifdef EVB_F91_MINI
                // Read the Micrel 100BaseTx Control register to determine link settings
                read_phy_reg( PHY_TX_CONTROL, &phy_data );
            #else
                // Read the AMD diagnostics register to determine link settings
                read_phy_reg( PHY_DIAG_REG, &phy_data );
            #endif
            /* link changed, re-set EMAC reg */
            phy_data &= PHY_MODE_MASK;  /* we only care about link mode bits */
            if((phy_data != phy_link_type) && (phy_data != PHY_MODE_DEFAULT)){
                set_emac_cfg1(phy_data);
                phy_link_type = phy_data;   /* remember state */
            }
            break;  /* OK - return */
        }
        else if(retry_cnt){
#if SHW_REG_DATA
//            kprintf("\n SREG:%04x", phy_data);
#endif
            retry_cnt--;   /* try again */
        }
        else{  /* Fail after 3x */
#if SHW_REG_DATA
            if(phy_link_type != 0)  /* were we previously connected? */
                kprintf("\n SREG:%04x", phy_data);
#endif
            Status = FALSE;
            phy_link_type = 0;  /* unknown */
        }
    }

    return( Status );
}

/*
|------------------------------------------------------------------
|  SET_EMAC_CFG1()  - setup EMAC_CFG1 reg according to link type
|
|  Pass phy_data according to PHY type( Micrel or AMD)
|------------------------------------------------------------------
*/
void set_emac_cfg1(WORD phy_data){

    #ifdef EVB_F91_MINI
        // Read the Micrel 100BaseTx Control register to determine link settings
        switch( phy_data & PHY_MODE_MASK ) {
            case( PHY_MODE_100_FD ):
                kprintf( "\n100 Mbps Full-Duplex " );
                EMAC_CFG1 = PADEN | CRCEN | FULLD;
                break;
            case( PHY_MODE_100_HD ):
                kprintf( "\n100 Mbps Half-Duplex " );
                EMAC_CFG1 = PADEN | CRCEN;
                break;
            case( PHY_MODE_10_FD ):
                kprintf( "\n10 Mbps Full-Duplex " );
                EMAC_CFG1 = PADEN | CRCEN | FULLD;
                break;
            case( PHY_MODE_10_HD ):
                kprintf( "\n10 Mbps Half-Duplex " );
                EMAC_CFG1 = PADEN | CRCEN;
                break;
            case( PHY_MODE_DEFAULT):  /* not sure what this means? */
                kprintf( "\nDefault ");
                break;
        }
    #else
        if( phy_data & PHY_100_MBPS )  {
            kprintf( "\n100 Mbps " );
        }
        else {
            kprintf( "\n10 Mbps " );
        }

        if( phy_data & PHY_FULL_DUPLEX ) {
            kprintf( "Full-Duplex " );
            EMAC_CFG1 = PADEN | CRCEN | FULLD;
        }
        else {
            kprintf( "Half-Duplex " );
            EMAC_CFG1 = PADEN | CRCEN;
        }
    #endif
#if SHW_REG_DATA
    kprintf("(TXCNTL:%04x) ", (unsigned)phy_data);
#endif
}


/* check for ESC key */
int chk_break(void){
    if(peek(SERIAL0)){
        if(getc(SERIAL0) == 0x1B){  /* ESC */
            kprintf("<Esc>"); 
            return(1);  
        }
    }
    return(0);
}
