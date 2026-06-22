/*
|======================================================================================
|   PDU_PWR  -  PDU Power Control task routines
|
|   These routines implement the main PDU Server task.
|
|   Routines Included here:
|   PWR_SVR_INIT()  -  initialize Power Server Task
|   PWR_PORT_TASK()  -  Power Server Port Handler Task
|   PWR_CONN_TASK()  -  Server Connection Handler Task
|   DO_PDU_CMD()  -  decode and process command
|   PWR_CMD_SETUP()  -  add SVR Debug CMD to shell menu
|   PWR_SHW_STAT()  -  print current Power status values
|   PWR_SET()  -  Set Power On/OFF
|   PWR_UPDATE_TASK()  -  Update POWER Task
|   SHW_ONOFF()  -  print ON or OFF
|  STR_ONOFF()  -  return "ON" or "OFF" string
|
|======================================================================================
*/


#include <kernel.h>
#include <shell.h>
#include <stdio.h>
#include <network.h>

#include "pdu.h"          //project globals
#include "conutil.h"      //console routines

#define  PWR_C   /* Take ownership of SVR globals */
#include "pdu_pwr.h"
#undef   PWR_C

#if ENB_PDU_SERVER    // OK to include server logic (else skip entire file) 

/*** local prototypes ***/
void do_pdu_cmd(DID prtdev);
void svr_shw_rx_msg(DID prtdev, BYTE fmt);
void svr_shw_tx_msg(DID prtdev, BYTE fmt);
char *str_mid(char *buf, WORD mid);
char *str_id(char *buf, WORD id);
char *str_pwrcmd(char *buf, BYTE cmd);


/*
|--------------------------------------------------------------------
|   PWR_SVR_INIT()  -  initialize Power Server Task
|
|   This function is called once at startup to initialize the PDU
|   server task and all related values.
|
|--------------------------------------------------------------------
*/
void pwr_svr_init(DID  prtdev, WORD ip_port)
{

    if(nv_pdu_verbose >= 1) 
        log_printf("\nInitializing PDU Pwr Server Task");

#if (PDU_BOARD_TYPE == ZILOG_BOARD)
    /* Configure Port A 
     |   PA0   Mode 1  Output     PA0_ROBOT_PWR_ON_N   (0=ON)
     |   PA1   Mode 1  Output     PA1_COUCH_PWR_ON_N   (0=ON)
     |   PA2   Mode 2  Input      PA2_SPARE
     |   PA3   Mode 2  Input      PA3_SPARE
     |   PA4   Mode 2  Input      PA4_ROBOT_PWR_STAT_N (0=status ON)
     |   PA5   Mode 2  Input      PA5_COUCH_PWR_STAT_N (0=status ON)
     |   PA6   Mode 2  Input      PA6_ROBOT_SVC_STAT_N (0=Service Mode ON)
     |   PA7   Mode 2  Input      PA7_COUCH_SVC_STAT_N (0=Serivce Mode ON)
    */
    porta_img = PA0_ROBOT_PWR_ON_N+PA1_COUCH_PWR_ON_N;  /* Turn OFF outputs */
    PA_DR = porta_img;
    PA_ALT2 = 0x00;
    PA_ALT1 = 0x00;
    PA_DDR = 0xFC;   /* 1:PA7..PA2=input, 0:PA1, PA0=outputs */
   
    /* Configure Port C
     |   PC0   Mode 1  Output     PC0_ROBOT_PWR_LED (1=on)
     |   PC1   Mode 1  Output     PC1_COUCH_PWR_LED (1=on)
     |   PC2   Mode 1  Output     PC2_ROBOT_STAT_LED_N (0=on)
     |   PC3   Mode 1  Output     PC3_COUCH_STAT_LED_N (0=on)
     |   PC4   Mode 1  Output     PC4_COMM_LED_N (0=on)
     |   PC5   Mode 1  Output     PC5_ROBOT_SVC_LED_N (0=on)
     |   PC6   Mode 1  Output     PC6_COUCH_SVC_LED_N (0=on)
     |   PC7   Mode 2  Input      PC7_SPARE
    */
    portc_img = PC2_ROBOT_STAT_LED_N
                    +PC3_COUCH_STAT_LED_N+PC4_COMM_LED_N
                    +PC5_ROBOT_SVC_LED_N+PC6_COUCH_SVC_LED_N;  /* all LEDS off */
    PC_DR = portc_img;
    PC_ALT2 = 0x00;
    PC_ALT1 = 0x00;
    PC_DDR = 0x80;   /* 1:PC7=input, 0:PC6..PC0=outputs */

#elif (PDU_BOARD_TYPE == HUB_BOARD)  
    /* Configure Port B
     |   PB0   Mode 1  Output     PB0_ROBOT_PWR_ON_N   (0=ON)
     |   PB1   Mode 1  Output     PB1_COUCH_PWR_ON_N   (0=ON)
     |   PB2   Mode 2  Input      PB2_ROBOT_PWR_STAT_N (0=status ON)
     |   PB3   Mode 2  Input      PB3_COUCH_PWR_STAT_N (0=status ON)
     |   PB4   Mode 2  Input      PB4_ROBOT_SVC_STAT_N (0=Service Mode ON)
     |   PB5   Mode 2  Input      PB5_COUCH_SVC_STAT_N (0=Serivce Mode ON)
     |   PB6   Mode 2  Input      spare
     |   PB7   Mode 2  Input      spare
    */
    portb_img = PB0_ROBOT_PWR_ON_N+PB1_COUCH_PWR_ON_N;  /* Turn OFF outputs */
    PB_DR = portb_img;
    PB_ALT2 = 0x00;
    PB_ALT1 = 0x00;
    PB_DDR = 0xFC;   /* 1:PB7..PB2=input, 0:PB1, PB0=outputs */

    /* Configure Port C
     |   PC0   Mode 1  Output     PC0_ROBOT_PWR_LED (1=on)
     |   PC1   Mode 1  Output     PC1_COUCH_PWR_LED (1=on)
     |   PC2   Mode 1  Output     PC2_ROBOT_STAT_LED_N (0=on)
     |   PC3   Mode 1  Output     PC3_COUCH_STAT_LED_N (0=on)
     |   PC4   Mode 1  Output     PC4_ROBOT_SVC_LED_N (0=on)
     |   PC5   Mode 1  Output     PC5_COUCH_SVC_LED_N (0=on)
     |   PC6   Mode 2  Input      spare
     |   PC7   Mode 2  Input      spare
    */
    portc_img = PC2_ROBOT_STAT_LED_N
                    +PC3_COUCH_STAT_LED_N+PC4_COMM_LED_N
                    +PC5_ROBOT_SVC_LED_N+PC6_COUCH_SVC_LED_N;  /* all LEDS off */
    PC_DR = portc_img;
    PC_ALT2 = 0x00;
    PC_ALT1 = 0x00;
    PC_DDR = 0x80;   /* 1:PC7=input, 0:PC6..PC0=outputs */

#else  //  PPDU BOARD
    /* Configure Port B
     |   PB0   Mode 1  Output     PB0_ROBOT_PWR_ON_N   (0=ON)
     |   PB1   Mode 1  Output     PB1_COUCH_PWR_ON_N   (0=ON)
     |   PB2   Mode 2  Input      PB2_ROBOT_PWR_STAT_N (0=status ON)
     |   PB3   Mode 2  Input      PB3_COUCH_PWR_STAT_N (0=status ON)
     |   PB4   Mode 2  Input      PB4_ROBOT_SVC_STAT_N (0=Service Mode ON)
     |   PB5   Mode 2  Input      PB5_COUCH_SVC_STAT_N (0=Serivce Mode ON)
     |   PB6   Mode 2  Input      PB6_ROBOT_DI_STAT_N  (0=Digital Input ON)
     |   PB7   Mode 2  Input      PB7_COUCH_DI_STAT_N  (0=Digital Input ON)
    */
    portb_img = PB0_ROBOT_PWR_ON_N+PB1_COUCH_PWR_ON_N;  /* Turn OFF outputs */
    PB_DR = portb_img;
    PB_ALT2 = 0x00;
    PB_ALT1 = 0x00;
    PB_DDR = 0xFC;   /* 1:PB7..PB2=input, 0:PB1, PB0=outputs */

    /* Configure Port C
     |   PC0   Mode 1  Output     PC0_ROBOT_PWR_LED (1=on)
     |   PC1   Mode 1  Output     PC1_COUCH_PWR_LED (1=on)
     |   PC2   Mode 1  Output     PC2_ROBOT_STAT_LED_N (0=on)
     |   PC3   Mode 1  Output     PC3_COUCH_STAT_LED_N (0=on)
     |   PC4   Mode 1  Output     PC4_ROBOT_SVC_LED_N (0=on)
     |   PC5   Mode 1  Output     PC5_COUCH_SVC_LED_N (0=on)
     |   PC6   Mode 1  Output     PC6_ROBOT_DIN_LED_N (0=on)
     |   PC7   Mode 1  Output     PC7_COUCH_DIN_LED_N (0=on)
    */
    portc_img = PC0_ROBOT_PWR_LED_N +PC1_COUCH_PWR_LED_N
               +PC2_ROBOT_STAT_LED_N+PC3_COUCH_STAT_LED_N
               +PC4_ROBOT_SVC_LED_N +PC5_COUCH_SVC_LED_N
               +PC6_ROBOT_DIN_LED_N +PC7_COUCH_DIN_LED_N;  /* all LEDS off */
    PC_DR = portc_img;
    PC_ALT2 = 0x00;
    PC_ALT1 = 0x00;
    PC_DDR = 0x00;   /* 1:none=input, 0:PC7..PC0=outputs */

    /* Configure Port D
     |   PD0   Mode 7  alt func   PD0_TXD0 (out)
     |   PD1   Mode 7  alt func   PD1_RXD0 (in)
     |   PD2   Mode 7  alt func   PD2_RTS0 (out)
     |   PD3   Mode 7  alt func   PD3_CTS0 (in)
     |   PD4   Mode 2  input      PD4_SPARE
     |   PD5   Mode 2  input      PD5_SPARE
     |   PD6   Mode 2  input      PD6_SPARE
     |   PD7   Mode 2  input      PD7_SPARE
    */
    PD_DR   = 0xFC;     /* don't care */
    PD_DDR  = 0xFF;     /* PD7-PD4:1=inputs, PD3-PD0:1=AltFunc */
    PD_ALT1 = 0x00;     
    PD_ALT2 = 0x0F;     /* PD3-0:1=altfunc */

#endif


    /* Ensure all is off */
    robot_stat = STAT_CMD_PWR;  /* force printouts */
    couch_stat = STAT_CMD_PWR;  /* force printouts */
    pwr_set(prtdev, PWR_OFF_CMD, PWR_ALL_CH);

    tot_msg_cnt = 0;
    /* Create and launch TCP Port Server task */
    port_taskpid = KE_TaskCreate((procptr)pwr_port_task, 1024, 15, 
                    "pdu_server", 2, CONSOLE, ip_port);
    if(port_taskpid){
        if(nv_pdu_verbose >= 2) 
            log_printf( "\nLaunching Master Server Task, PID:%X", port_taskpid);
        pdu_server_run = 1;
        pdu_svr_port = ip_port;
        KE_TaskResume(port_taskpid);
    }
    else{
        pdu_server_run = 0;
        pdu_svr_port = 0;
        if(nv_pdu_verbose >= 1) 
            log_printf( "\nError launching master server task");
    }

    pdu_session_tmr = 0;

    /* Create and launch Power Update task */
    pwr_taskpid = KE_TaskCreate((procptr)pwr_update_task, 1024, 15, 
                    "pdu_update", 1, CONSOLE);
    if(port_taskpid){
        if(nv_pdu_verbose >= 2) 
            log_printf( "\nLaunching Power Update Task, PID:%X", pwr_taskpid);
        KE_TaskResume(pwr_taskpid);
    }
    else{
        pdu_server_run = 0;  /* shut down server */
        if(nv_pdu_verbose >= 1) 
            log_printf( "\nError launching PDU Update task");
    }

}

/*
|-------------------------------------------------------------------------
|   PWR_PORT_TASK()  -  Power Server Port Handler Task
|
|   This task run in a seperate thread and manages the TCP/IP PORT
|   server actions.    In general it will wait for a request from a
|   remote device to open a connection, at which time it will span 
|   a new connection task to handle the necessary socket communications.
|
|   This task is created from the svr_init() function.
|
|   Actions Here:
|      Open TCP server port
|      Wait for any connection request from remote sockets
|          Span Comm task for first open connection
|          Refuse any additional connections, until others are closed.
|      Repeat
|-------------------------------------------------------------------------
*/
PROCESS  pwr_port_task(
    DID  prtdev,     /* console device to print messages to */
    WORD port
    )
{

    SYSCALL  stat;   /* INT16 */
    PID  taskpid;
    struct tcpstat info;
    char sbuf[20];

    if(nv_pdu_verbose >= 2) 
        log_printf("\nPDU server attempting to open port: %d", port);
    pdu_server_dev = open(TCP, ANYFPORT, (char *)port);
    if(pdu_server_dev){
        if(nv_pdu_verbose >= 1) 
            log_printf("\nSvr Port Open successful, port:%d ID:%X", port, pdu_server_dev);
        /* Set Listen Queue Length - how many open requests can be queued up waiting for server */
        if(nv_pdu_verbose >= 3) 
            log_printf("\nSvr setting TCPC_LISTENQ: %d", nv_pdu_lstnq);
        stat = control(pdu_server_dev, TCPC_LISTENQ, (char *)nv_pdu_lstnq, 0);
        if(stat != OK){
            if(nv_pdu_verbose >= 3) 
                log_printf("\nSvr Failed to set TCPC_LISTENQ (%d)", stat);
        }
        while(pdu_server_run){ /* loop until told to stop */
            if(nv_pdu_verbose >= 2) 
                log_printf("\nPDU Server Waiting for connection (%d)...", pdu_conn_cnt);
            stat = control(pdu_server_dev, TCPC_ACCEPT, (char *)&pdu_conn_dev, 0);
            if((stat != OK)||(pdu_conn_dev==NULLPTR)){
                if(nv_pdu_verbose >= 1) 
                    log_printf("\nServer ACCEPT failed: %d", stat);
                break;  /* likely port was closed from stop command */
            }
            /* Handle new connection - up to max number at once */
            else if(pdu_conn_cnt < nv_pdu_max_conn){   
                control(pdu_conn_dev, TCPC_STATUS, (char *)&info, NULLPTR);
                if((nv_pdu_verbose >= 2) || (pdu_session_tmr == 0)) {
                    log_printf( "\n\nSvr Connection opened");
                    if(nv_pdu_verbose >= 3) 
                        log_printf( " (id:%X)", pdu_conn_dev);
                    log_printf( " from: %s:%u", 
                        ip2dot(sbuf, info.ts_faddr), info.ts_fport);
                }

                /* Set KEEP Alive to 1 minute (timeout?) */
                if(nv_pdu_verbose >= 2) 
                    log_printf( "\nSvr setting TCPC_KEEP_ALIVE:%d", nv_pdu_keepalive);
                stat = control(pdu_conn_dev, TCPC_KEEP_ALIVE, (char *)nv_pdu_keepalive, 0);
                if(stat != OK){
                    if(nv_pdu_verbose >= 2) 
                        log_printf( " ** Stat:%d", stat);
                }

                /* Optionally set/clear TCP_DELACK control */
                if(nv_pdu_tcp_delack == 1){
                     control(pdu_conn_dev, TCPC_COPT, (char *)TCP_DELACK, 0);
                     if(nv_pdu_verbose >= 2) 
                         log_printf("\nClear TCP_DELACK");              
                }
                else if(nv_pdu_tcp_delack == 2){
                     control(pdu_conn_dev, TCPC_SOPT, (char *)TCP_DELACK, 0);
                     if(nv_pdu_verbose >= 2) 
                         log_printf("\nSet TCP_DELACK");              
                }
                /* else use default - should be cleared */

                /* launch connection task */
                taskpid= KE_TaskCreate((procptr)pwr_conn_task, 2048, 15, 
                             "pdu_conn", 2, prtdev, pdu_conn_dev);
                if(taskpid){
                    if(nv_pdu_verbose >= 3) 
                        log_printf( "\nLaunching Server Connection Task, PID:%X", taskpid);
                    pdu_conn_cnt++;
                    KE_TaskResume(taskpid);
                }
                else{
                    if(nv_pdu_verbose >= 1) 
                        log_printf( "\nError launching server connection task");
                    close(pdu_conn_dev);
                }
            }
            else{ /* already have MAX number of connections open - don't accept any more */
                if(nv_pdu_verbose >= 2) 
                   log_printf( "\nSvr Refusing connection ID:%X from ", pdu_conn_dev);
                control(pdu_conn_dev, TCPC_STATUS, (char *)&info, NULLPTR);
                if(nv_pdu_verbose >= 2) 
                    log_printf( "Remote socket: %s:%u", 
                          ip2dot(sbuf, info.ts_faddr), info.ts_fport);
                close(pdu_conn_dev);  
            }
        } 
        /* come here if connection fails - likely closed with STOP shell cmd */
        /* tell all conn tasks to stop */
        pdu_conn_cnt = 0; 
    }
    else{
        if(nv_pdu_verbose >= 1) 
            log_printf( "\nUnable to open server port: %d", port);
    }
    if(nv_pdu_verbose >= 1) 
        log_printf( "\nPDU Server terminating...\n");
    pdu_server_run = 0;
    return(OK);

}


/*
|--------------------------------------------------------------------
|   PWR_CONN_TASK()  -  Server Connection Handler Task
|
|   This routine is a seperate process which manages the TCP/IP
|   communications from a remote socket.   This task is created
|   whenever a remote device opens a connection to our port.
|
|   In general it will:
|      Wait for command messages
|      Decode and process cmd
|      Send Response message
|      Exit on Timeout or Read Failure
|
|   This task is created from the svr_port_task() process.
|--------------------------------------------------------------------
*/
PROCESS  pwr_conn_task(
    DID  prtdev,        /* console device to print messages to */
    DID  conn_dev   /* ID of TCP connection opened for comm */
    )
{
    BYTE rxcnt;     /* received byte index */
    WORD msg_size;  /* Total size for current message (bytes) */
    WORD cksum;
    SYSCALL  stat;

    if(nv_pdu_verbose >= 3) 
        log_printf( "\nPDU Svr Connection Task running, ID:%X", conn_dev);
    rxcnt = 0; 
    msg_size = 12;  /* expect at least 12 bytes */

    while(pdu_conn_cnt){  /* cleared if we need to abort */
        while(1){
            /* wait for at least one byte ready (block until ready or error) */
            stat = getc(conn_dev);
            if(stat < 0)  /*  error - likely connection closed */
                break;
            rx_buf.b[rxcnt] = (BYTE)stat; 
            rxcnt++;
            if(rxcnt == 1){  /* just received Start of message? */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
                portc_img &= ~PC4_COMM_LED_N;  /* ON */
                PC_DR = portc_img;
#else  // HUB BOARD or PPDU BOARD
                porta_img &= ~PA5_COMM_LED_N;  /* ON */
                PA_DR = porta_img;  /* set LED status */
#endif

                if(rx_buf.b[0] != LOWBYTE(MSG_SYNC))  /* should be 0x16 */
                    rxcnt = 0;  /* re-sync */
            }
            else if(rxcnt == 2){
                if(rx_buf.b[1] != HIGHBYTE(MSG_SYNC))  /* should be 0x16 */
                    rxcnt = 0;  /* re-sync */
            }
            else if(rxcnt == 4){ /* 2nd word must match Destination ID of PDU */
                if(rx_buf.w[1] != nv_pdu_msg_id){  
                    rxcnt = 0;  /* re-sync */
                    if(nv_pdu_verbose >= 2) 
                        log_printf( "\nSvr RX Error, bad DestID: %d", rx_buf.w[1]);
                }
                else {
                    cksum = rx_buf.w[1];  /* start cksum (Note: does not include sync pattern) */
                }
            }
            else if(rxcnt == 6){ /* 3rd word must match Source ID of TDS */
                if(rx_buf.w[2] != nv_tds_msg_id){
                    rxcnt = 0;  /* re-sync */
                    if(nv_pdu_verbose >= 2) 
                        log_printf( "\nSvr RX Error, bad SourceID: %d", rx_buf.w[2]);
                }
                else {
                    cksum ^= rx_buf.w[2];
                }
            }
            else if(rxcnt == 8){ /* 4th word is Message ID - any value is allowed */
                cksum ^= rx_buf.w[3];
            }
            else if(rxcnt == 10){ /* 5th word is Length of Body - any value is allowed */
                msg_size = 12 + rx_buf.w[4];  /* total # of bytes to receive in this message */
                if(msg_size > RX_BUF_SIZ){  /* don't allow buffer to overrun */
                    rxcnt = 0;  /* re-sync */
                    msg_size = 12;
                    if(nv_pdu_verbose >= 2) 
                        log_printf( "\nSvr RX Error, body too long: %d", msg_size);
                }
                else{
                    cksum ^= rx_buf.w[4];
                }
            }
            else {
                if(rxcnt == 12){ /* 6th word is checksum which must match  */
                    if(rx_buf.w[5] != cksum){
                        rxcnt = 12;  /* start at beginning*/
                        if(nv_pdu_verbose >= 2) 
                            log_printf( "\nSvr RX Error, bad cksum: %04Xh should be:%04Xh", cksum, rx_buf.w[5]);
                    }
                }
                /* wait for more bytes (if needed) */
                if(rxcnt >= msg_size){  
                    tot_msg_cnt++;  /* total number of messages processed */

                    do_pdu_cmd(prtdev);     /* decode and process command. Response is setup in TX_BUF[] */

                    /* Now send response */
                    stat = write(conn_dev, (char *)tx_buf.b, 12+tx_buf.w[4]);
                    if(stat < 0){  /* error - likely connection closed */
                        if(nv_pdu_verbose >= 3) 
                            log_printf( "\nSvr Conn write failed");
                        break;
                    }
                    /* re-sync on start of next message */
                    rxcnt = 0;  
                    msg_size = 12;             
                }
            }
            if(rxcnt == 0){  /* Just sent Response (or aborted) */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
                portc_img |= PC4_COMM_LED_N;  /* OFF */
                PC_DR = portc_img;
#else  // HUB BOARD or PPDU BOARD
                porta_img |= PA5_COMM_LED_N;  /* OFF */
                PA_DR = porta_img;  /* set LED status */
#endif
            }

        } /* end while peek() */

        if(stat < 0){   
            if(nv_pdu_verbose >= 2) 
                log_printf( "\nSvr Conn read failed (%d)", stat);
            break;
        }
    }
    if(conn_dev){
        if(nv_pdu_verbose >= 2) 
            log_printf( "\nSvr Closing conn device: %X", conn_dev);
        stat = close(conn_dev);
        if(stat != OK)
            if(nv_pdu_verbose >= 1) 
                log_printf("\nSvr Error closing device: %X", conn_dev);
    }
    if(pdu_conn_cnt > 0)
        pdu_conn_cnt--;  
    if(nv_pdu_verbose >= 2) 
        log_printf( "\nSvr Connection Task complete.");
    return(OK);
}


/*
|------------------------------------------------------------------------
|   DO_PDU_CMD()  -  decode and process command
|
|   Message Format:
|
|   RX_BUF.W[]:
|        [0] = Sync pattern:  0x1616
|        [1] = Destination ID (PDU):  8001
|        [2] = Source ID (TDS):   1001
|        [3] = Message ID (command to execute):
|                MSG_PING_CMD:        101
|                MSG_GETSTAT_CMD:     111
|                MSG_GETVERS_CMD:     121
|                MSG_PWRON_CMD:       201
|                MSG_PWROFF_CMD:      211
|        [4] = Length of message body (bytes) 0..n
|        [5] = Header Checksum:
|                Logical XOR (word wise) of Destination ID, Source ID, 
|                Message ID and Length of body.
|        
|   For cmds which require non-zero length message bodies:
|    RX_BUF.B[12]..[12+length] hold data bytes 
|
|
|  Upon Return, this routine will fill the TX_BUF[] array with the 
|  required data response.
|------------------------------------------------------------------------
*/
void do_pdu_cmd(DID prtdev)
{

    BYTE i;
    BYTE siz;

    if(nv_pdu_verbose >= 5) {
        svr_shw_rx_msg(prtdev, 0);  /* RAW messsage */
        if(telnet_open)
            svr_shw_rx_msg(telnet_dev, 0);  /* RAW messsage */
    }
    if(nv_pdu_verbose >= 4) {
        svr_shw_rx_msg(prtdev, 1);  /* Formatted Msg */
        if(telnet_open)
            svr_shw_rx_msg(telnet_dev, 1);  /* RAW messsage */
    }

    /* first copy Command Header into TX_BUF */
    tx_buf.w[0] = MSG_SYNC;     /* normaly 0x1616 */
    tx_buf.w[1] = rx_buf.w[2];  /* Destination ID of whoever sent command (normally TDS) */
    tx_buf.w[2] = nv_pdu_msg_id;  /* Source ID (PDU) */
    tx_buf.w[3] = rx_buf.w[3]+1;  /* reply Message ID is always +1 */
    tx_buf.w[4] = 0;   /* start with no data bytes to return */

    switch(rx_buf.w[3]){
        case MSG_PWRON_CMD:
        case MSG_PWROFF_CMD:
        case MSG_GETSTAT_CMD:
            if(rx_buf.w[3] == MSG_PWRON_CMD){
                pwr_set(prtdev, PWR_ON_CMD, rx_buf.b[12]);
            }
            else if(rx_buf.w[3] == MSG_PWROFF_CMD){
                pwr_set(prtdev, PWR_OFF_CMD, rx_buf.b[12]);
            }
            /* else MSG_GETSTAT_CMD */

            /*  Note: response is same for all 3 cmds */
            /* 
             |  Length of Message Body:  16 bytes
             |
             |  Message Body Format:
             |    tx_buf.b[12] = Robot Status
             |                     bit 0 [0x01]:  Robot Service Mode: 0=OFF, 1=ON
             |                     bit 1 [0x02]:  Robot Actual Power Status: 0=OFF, 1=ON
             |                     bit 2 [0x04]:  Robot Commanded Power: 0=OFF, 1=ON
             |                     bit 3 [0x08]:  Robot Digital Input: 0=OFF, 1=ON
             |                     bit 4 [0x10]:  reserved, 0
             |                     bit 5 [0x20]:  reserved, 0
             |                     bit 6 [0x40]:  reserved, 0
             |                     bit 7 [0x80]:  reserved, 0
             |    tx_buf.b[13] = Couch Status
             |                     bit 0 [0x01]:  Couch Service Mode: 0=OFF, 1=ON
             |                     bit 1 [0x02]:  Couch Actual Power Status: 0=OFF, 1=ON
             |                     bit 2 [0x04]:  Couch Commanded Power: 0=OFF, 1=ON
             |                     bit 3 [0x08]:  Couch Digital Input: 0=OFF, 1=ON
             |                     bit 4 [0x10]:  reserved, 0
             |                     bit 5 [0x20]:  reserved, 0
             |                     bit 6 [0x40]:  reserved, 0
             |                     bit 7 [0x80]:  reserved, 0
             |    tx_buf.b[14] = 0;  
             |    tx_buf.b[15] = 0;
             |    tx_buf.b[16] = 0;
             |    tx_buf.b[17] = 0;
             |    tx_buf.b[18] = 0;
             |    tx_buf.b[19] = 0;
             |    tx_buf.b[20] = 0;
             |    tx_buf.b[21] = 0;
             |    tx_buf.b[22] = 0;
             |    tx_buf.b[23] = 0;
             |    tx_buf.b[24] = 0;
             |    tx_buf.b[25] = 0;
             |    tx_buf.b[26] = 0;
             |    tx_buf.b[27] = 0;
             */
             tx_buf.b[12] = robot_stat;   
             tx_buf.b[13] = couch_stat;
             tx_buf.b[14] = 0;
             tx_buf.b[15] = 0;
             tx_buf.b[16] = 0;
             tx_buf.b[17] = 0;
             tx_buf.b[18] = 0;
             tx_buf.b[19] = 0;
             tx_buf.b[20] = 0;
             tx_buf.b[21] = 0;
             tx_buf.b[22] = 0;
             tx_buf.b[23] = 0;
             tx_buf.b[24] = 0;
             tx_buf.b[25] = 0;
             tx_buf.b[26] = 0;
             tx_buf.b[27] = 0;
             tx_buf.w[4] = 16;  /* 16 bytes */
             break;

        case MSG_GETVERS_CMD:
            /* 
             |  Length of Message Body:  6 bytes
             |
             |  Message Body Format:
             |    tx_buf.b[12] = Version_Minor  ".YZ"  (0..99)
             |    tx_buf.b[13] = Version_Major  "X."   (0..9)
             |    tx_buf.b[14] = Version_Day   (0..31)
             |    tx_buf.b[15] = Version_Month (1..12)
             |    tx_buf.b[16] = Version_Year  (0..99) (base year 2000)
             |    tx_buf.b[17] = 0
             */
             tx_buf.b[12] = Version_Minor;  
             tx_buf.b[13] = Version_Major;
             tx_buf.b[14] = Version_Day;
             tx_buf.b[15] = Version_Month;
             tx_buf.b[16] = Version_Year;
             tx_buf.b[17] = 0;
             tx_buf.w[4] = 6;  /* 6 bytes */
             break;

        case MSG_PING_CMD:
        default:  /* treat all other unknown commands the same as PING */
            /* do nothing, just return rely */
            break;
    }

    /* calc Checksum of TX packet */
    tx_buf.w[5] = tx_buf.w[1] ^ tx_buf.w[2] ^ tx_buf.w[3] ^ tx_buf.w[4];  /* header chksum */


    if(nv_pdu_verbose >= 5) {
        svr_shw_tx_msg(prtdev, 0);  /* "\nSvr TX Msg...." */
        if(telnet_open)
            svr_shw_tx_msg(telnet_dev, 0);  /* "\nSvr TX Msg...." */
    }            
    if(nv_pdu_verbose >= 4) {
        svr_shw_tx_msg(prtdev, 1);  /* "\nSvr TX Msg...." */
        if(telnet_open)
            svr_shw_tx_msg(telnet_dev, 1);  /* "\nSvr TX Msg...." */
    }            

    /* optionally reset session timeout on ANY valid command */
    if(nv_pdu_cfg & PDU_RST_SESSION_ANY_CMD){
        pdu_session_tmr = 1;  /* restart ON timer */
    }
}



/*
|------------------------------------------------------------------------
|   PDU_CMD_SETUP()  -  add SVR Debug CMD to shell menu
|------------------------------------------------------------------------
*/
struct cmdent  PDU_Cmd =
{
    "pdu",         /* Name of command */
    TRUE,          /* run as BuiltIn cmd (only choice) */
    x_pdu_cmd,     /* name of cmd function */
    NULL,          /* Next cmd in list (only one, so NULL) */

};

void  PDU_Cmd_setup(void)
{
    shell_add_commands(&PDU_Cmd, 1);   /* add cmd to shell */
    kprintf("\nPDU cmd added to shell");
}


/*
|------------------------------------------------------------------------
|   X_PDU_CMD()  -  PDU Power Debug Shell Command
|
|   This shell command supports various Server debug tasks.
|
|  Usage:
|       pdu  stat    -print server status values
|       pdu          -same as stat cmd
|       pdu  <on|off> <channel>  -  Turn specified <channel> on or off
|                       0 = Robot
|                       1 = Couch
|                      255 = both
|
|------------------------------------------------------------------------
*/
COMMAND  x_pdu_cmd(
    struct shvars *   Shl,
    DID     stdin,
    DID     prtdev,
    DID     stderr,
    WORD    nargs,
    char *   args[]
)
{
    char c;
    BYTE  ch;
    WORD  port;
    
    if(nargs >= 2){  /* at least one parameter */
        if(!(strcmp(args[1], "stat"))){
            pwr_shw_stat(prtdev);
        }
        else if(!(strcmp(args[1], "quit"))){
            if(pdu_server_run){
                dev_printf(prtdev, "\nShutting down PDU server");
                close(pdu_server_dev);  /* Note: killing primary TCP will force connection devices to fail, then close */
                pdu_server_dev = NULLPTR;
                pdu_server_run = 0;  /* ask server to shut down */
            }
            else{
                dev_printf(prtdev, "\nPDU Server not running");
            }
        }
        else if(!(strcmp(args[1], "start"))){
            if(pdu_server_run){
                dev_printf(prtdev, "\nPDU Server already running");
            }
            else {
                if(nargs >= 3)
                    /* port number specified on cmd line */
                    port = (WORD)strtol(args[2], NULL, 10);  
                else  /* use CFG value */
                    port = nv_pdu_port;
                if(port == 0){
                    dev_printf(prtdev, "\nRequires non-zero PDU_PORT number");
                }
                else{  /* Startup Server */
                    pwr_svr_init(prtdev, port);
                }
            }
        }
        else if(nargs >= 3){
            ch = (BYTE)strtol(args[2], NULL, 10);  
            if(!(strcmp(args[1], "on"))){
                pwr_set(prtdev, PWR_ON_CMD, ch);
            }
            else if(!(strcmp(args[1], "off"))){
                pwr_set(prtdev, PWR_OFF_CMD, ch);
            }
        }
        else {  /* Show help */
            dev_printf(prtdev, "\nUsage:  pdu  stat   ");
            dev_printf(prtdev, "\n        pdu  <on | off>  <channel>");
            dev_printf(prtdev, "\n             channels: <0=Robot, 1=Couch, 255=All>");
            dev_printf(prtdev, "\n        pdu  quit   "); 
            dev_printf(prtdev, "\n        pdu  start <port> ");
        }
    }
    else{  /* No parameters - default to stat cmd */
        pwr_shw_stat(prtdev);
    }
    dev_printf(prtdev, "\n");
    return(OK);
}


/*
|------------------------------------------------------------------------
|   PWR_SHW_STAT()  -  print current Power status values
|------------------------------------------------------------------------
*/
void pwr_shw_stat(DID prtdev)
{
    dev_printf(prtdev, "\n*** PDU Server Status ***");
    dev_printf(prtdev, "\nRobotStat: %02Xh   CouchStat:%02Xh ", robot_stat,  couch_stat);
    dev_printf(prtdev, "\ntclk:%u  pdu_session_tmr:%u  tot_msg_cnt:%u", tclk, pdu_session_tmr, tot_msg_cnt);
    dev_printf(prtdev, "\npdu_server_run:%d  pdu_svr_port:%d  pdu_conn_cnt:%d", 
         pdu_server_run, pdu_svr_port, pdu_conn_cnt);
    dev_printf(prtdev, "\nPA:%02Xh  PB:%02Xh  PC:%02Xh", porta_img, portb_img, portc_img); 

 
    svr_shw_rx_msg(prtdev, 0);  /* "\nSvr RX Msg....") */
    svr_shw_tx_msg(prtdev, 0);  /* "\nSvr TX Msg....") */

    dev_printf(prtdev, "\n");
 
}

/*
|----------------------------------------------------
|   SVR_SHW_RX_MSG()  -  show RX message 
|----------------------------------------------------
*/
void svr_shw_rx_msg(DID prtdev, BYTE fmt)
{
    BYTE siz, i;
    char sbuf[20];

    siz = 12+rx_buf.w[4];
    if(siz > RX_BUF_SIZ)
        siz = RX_BUF_SIZ;

    dev_printf(prtdev, "\nSvr RX Msg[%u]: ", tot_msg_cnt);
    if(fmt){  /* show formatted */
        dev_printf(prtdev, "Sync:%04Xh", rx_buf.w[0]);
        dev_printf(prtdev, " DID:%d-%s", rx_buf.w[1], str_id(sbuf, rx_buf.w[1]));
        dev_printf(prtdev, " SID:%d-%s", rx_buf.w[2], str_id(sbuf, rx_buf.w[2]));
        dev_printf(prtdev, " MID:%d-%s", rx_buf.w[3], str_mid(sbuf, rx_buf.w[3]));
        dev_printf(prtdev, "\n                 BCNT:%d",  rx_buf.w[4]);
        dev_printf(prtdev, " CKSUM:%04Xh",  rx_buf.w[5]);
        if(rx_buf.w[4] > 0){  /* any data bytes? */
            dev_printf(prtdev, " Data: ");
            if((rx_buf.w[3] == MSG_PWRON_CMD) || (rx_buf.w[3] == MSG_PWROFF_CMD)){
                dev_printf(prtdev, "%s (%d)", str_pwrcmd(sbuf, rx_buf.b[12]), rx_buf.b[12]);
            }
            else{  /* show raw */
                for(i=12; i<siz; i++)
                    dev_printf(prtdev, "%02X.", rx_buf.b[i]);
            }
        }
    }
    else{  /* show RAW format */
        for(i=0; i<siz; i++)
            dev_printf(prtdev, "%02X.", rx_buf.b[i]);
    }
}


/*
|----------------------------------------------------
|   SVR_SHW_TX_MSG()  -  show TX message 
|----------------------------------------------------
*/
void svr_shw_tx_msg(DID prtdev, BYTE fmt)
{
    BYTE siz, i;
    char sbuf[20];

    siz = 12+tx_buf.w[4];
    if(siz > TX_BUF_SIZ)
        siz = TX_BUF_SIZ;
    dev_printf(prtdev, "\nSvr TX Msg[%u]: ", tot_msg_cnt);
    if(fmt){  /* show formatted */
        dev_printf(prtdev, "Sync:%04Xh", tx_buf.w[0]);
        dev_printf(prtdev, " DID:%d-%s", tx_buf.w[1], str_id(sbuf, tx_buf.w[1]));
        dev_printf(prtdev, " SID:%d-%s", tx_buf.w[2], str_id(sbuf, tx_buf.w[2]));
        dev_printf(prtdev, " MID:%d-%s", tx_buf.w[3], str_mid(sbuf, tx_buf.w[3]));
        dev_printf(prtdev, "\n                 BCNT:%d",  tx_buf.w[4]);
        dev_printf(prtdev, " CKSUM:%04Xh:",  tx_buf.w[5]);
        if(tx_buf.w[4] > 0){  /* any data bytes? */
            dev_printf(prtdev, " Data: ");
            for(i=12; i<siz; i++)
                dev_printf(prtdev, "%02X.", tx_buf.b[i]);
        }
    }
    else{  /* show RAW format */
        for(i=0; i<siz; i++)
            dev_printf(prtdev, "%02X.", tx_buf.b[i]);
    }
}

/* Convert Device ID into printable string 
|    8001 = "PDU"
|    1001 = "TDS"
|    else = "???"
*/
char *str_id(char *buf, WORD id){

    if(id == nv_tds_msg_id)
        strcpy(buf, "TDS");
    else if(id == nv_pdu_msg_id)
        strcpy(buf, "PDU");
    else
        strcpy(buf, "???");
    return(buf);
}  


/* Convert Message ID into printable string 
|    101/102 = "Ping"
|    111/112 = "GetStat"
|    121/122 = "GetVer"
|    201/202 = "PwrOn"
|    211/211 = "PwrOff"
|    else = "???"
*/
char *str_mid(char *buf, WORD mid){

    switch(mid){
        case MSG_PING_CMD:
            strcpy(buf, "PingReq");
            break;
        case MSG_PING_RSP:
            strcpy(buf, "PingRsp");
            break;
        case MSG_GETSTAT_CMD:
            strcpy(buf, "GetStatReq");
            break;
        case MSG_GETSTAT_RSP:
            strcpy(buf, "GetStatRsp");
            break;
        case MSG_GETVERS_CMD:
            strcpy(buf, "GetVerReq");
            break;
        case MSG_GETVERS_RSP:
            strcpy(buf, "GetVerRsp");
            break;
        case MSG_PWRON_CMD:
            strcpy(buf, "PwrOnReq");
            break;
        case MSG_PWRON_RSP:
            strcpy(buf, "PwrOnRsp");
            break;
        case MSG_PWROFF_CMD:
            strcpy(buf, "PwrOffReq");
            break;
        case MSG_PWROFF_RSP:
            strcpy(buf, "PwrOffRsp");
            break;
        default:
            strcpy(buf, "???");
            break;
    }
    return(buf);
}  


/* Convert Power Command value into printable string 
|     0 = "Robot"
|     1 = "Couch"
|   255 = "All"
|  else = "???"
*/
char *str_pwrcmd(char *buf, BYTE cmd){
    if(cmd == 0)
        strcpy(buf, "Robot");
    else if(cmd == 1)
        strcpy(buf, "Couch");
    else if(cmd == 255)
        strcpy(buf, "All");
    else
        strcpy(buf, "???");
    return(buf);
}  

/*
|------------------------------------------------------------------------
|   PWR_SET()  -  Set Power On/OFF
|------------------------------------------------------------------------
*/
void pwr_set(
    DID  prtdev, /* where to print status */
    BYTE on,    /* Cmd:  0=PWR_OFF_CMD, 1=PWR_ON_CMD */
    BYTE ch     /* Channel: 0=PWR_ROBOT_CH, 1=PWR_COUCH_CH, 2=PWR_ALL_CH */
    )
{
    BYTE  old_stat;
    char sbuf[20];

    if(nv_pdu_verbose >= 4) 
        log_printf( "\npwr_set: %d %d", on, ch);

    old_stat = robot_stat;
    if((ch == PWR_ROBOT_CH) || (ch == PWR_ALL_CH)){  /* Robot */
        if(on == PWR_ON_CMD){
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
            porta_img &= ~PA0_ROBOT_PWR_ON_N;
            portc_img &= ~PC0_ROBOT_PWR_LED_N;
#elif (PDU_BOARD_TYPE == HUB_BOARD)
            portb_img &= ~PB0_ROBOT_PWR_ON_N;
            portc_img |= PC0_ROBOT_PWR_LED;     /* ON */
#else   // PPDU BOARD
            portb_img &= ~PB0_ROBOT_PWR_ON_N;
            portc_img &= ~PC0_ROBOT_PWR_LED_N;
#endif
            robot_stat |= STAT_CMD_PWR;  /*  Robot cmd is ON */
        }
        else { /* off */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
            porta_img |= PA0_ROBOT_PWR_ON_N;
            portc_img |= PC0_ROBOT_PWR_LED_N;
#elif  (PDU_BOARD_TYPE == HUB_BOARD)
            portb_img |= PB0_ROBOT_PWR_ON_N;
            portc_img &= ~PC0_ROBOT_PWR_LED;
#else  // PPDU BOARD
            portb_img |= PB0_ROBOT_PWR_ON_N;
            portc_img |= PC0_ROBOT_PWR_LED_N;
#endif
            robot_stat &= ~STAT_CMD_PWR;  /* Robot cmd is OFF */
        }
    }

    /* Show Status changes */
    if(nv_pdu_verbose >= 1){
        if((robot_stat ^ old_stat) & STAT_CMD_PWR)
            log_printf( "\nRobot Pwr Set: %s", str_onoff(sbuf, robot_stat & STAT_CMD_PWR));
    }


    old_stat = couch_stat;
if((ch == PWR_COUCH_CH) || (ch == PWR_ALL_CH)){  /* Couch */
        if(on == PWR_ON_CMD){
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
            porta_img &= ~PA1_COUCH_PWR_ON_N;
            portc_img &= ~PC1_COUCH_PWR_LED_N;
#elif (PDU_BOARD_TYPE == HUB_BOARD) 
            portb_img &= ~PB1_COUCH_PWR_ON_N;
            portc_img |= PC1_COUCH_PWR_LED;
#else   //  PPDU_BOARD
            portb_img &= ~PB1_COUCH_PWR_ON_N;
            portc_img &= ~PC1_COUCH_PWR_LED_N;
#endif
            couch_stat |= STAT_CMD_PWR;  /* Couch cmd is ON */
        }
        else { /* off */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
            porta_img |= PA1_COUCH_PWR_ON_N;
            portc_img |= PC1_COUCH_PWR_LED_N;
#elif (PDU_BOARD_TYPE == HUB_BOARD)
            portb_img |= PB1_COUCH_PWR_ON_N;
            portc_img &= ~PC1_COUCH_PWR_LED;
#else  // PPDU BOARD
            portb_img |= PB1_COUCH_PWR_ON_N;
            portc_img |= PC1_COUCH_PWR_LED_N;  /* OFF */
#endif
            couch_stat &= ~STAT_CMD_PWR;  /* Couch cmd is OFF */
        }
    }
    /* Show Status changes */
    if(nv_pdu_verbose >= 1){
        if((couch_stat ^ old_stat) & STAT_CMD_PWR)
            log_printf( "\nCouch Pwr Set: %s", str_onoff(sbuf, couch_stat & STAT_CMD_PWR));
    }


    /* Update output ports */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
    PA_DR = porta_img;
#else  // HUB BOARD or PPDU_BOARD
    PB_DR = portb_img;
#endif
    PC_DR = portc_img;

    pdu_session_tmr = 1;  /* restart ON timer */


}


/*
|------------------------------------------------------------------------
|   PWR_UPDATE_TASK()  -  Update POWER Task
|
|   This routine is run every 10msec to update PDU Server power tasks.
|  
|   Tasks:
|     1)  Poll input status ports, debouce and determine current
|         power on/off status.
|     2)  Check for connection timeout, turn off power if so.
|
|------------------------------------------------------------------------
*/
PROCESS pwr_update_task(
    DID  prtdev /* where to print status */
    )
{
    static BYTE db_cnt;        
    static BYTE tclk100;
    static BYTE last_port = 0xFF;   /* force printout on wakeup */
    static BYTE old_robot_stat;
    static BYTE old_couch_stat;
    char sbuf[20];

    BYTE val;   

    if(nv_pdu_verbose >= 2)
        log_printf( "\nSvr Pwr Update Task running..");

    while(pdu_server_run){  /* stop if requested */
        /* Poll Input port pins, debounce and update global status */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
        val = PA_DR & (PA4_ROBOT_PWR_STAT_N+PA5_COUCH_PWR_STAT_N+PA6_ROBOT_SVC_STAT_N+PA7_COUCH_SVC_STAT_N);
#elif (PDU_BOARD_TYPE == HUB_BOARD)  // HUB BOARD
        val = PB_DR & (PB2_ROBOT_PWR_STAT_N+PB3_COUCH_PWR_STAT_N+PB4_ROBOT_SVC_STAT_N+PB5_COUCH_SVC_STAT_N);
#else  // PPDU BOARD
        val = PB_DR & (PB2_ROBOT_PWR_STAT_N+PB3_COUCH_PWR_STAT_N
                +PB4_ROBOT_SVC_STAT_N+PB5_COUCH_SVC_STAT_N
                +PB6_ROBOT_DIN_STAT_N+PB7_COUCH_DIN_STAT_N);  /* new for PPDU board */
#endif
        if(val != last_port) {
            last_port = val;
            db_cnt = nv_pstat_db;  /* Restart debounce count */
        }
        else{  /* no change this time */
            if(db_cnt)
                db_cnt--;
            else{ 
                /* if no change for 50msec, then use new value */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
                if(val & PA4_ROBOT_PWR_STAT_N) {
                    robot_stat &= ~STAT_ACT_PWR;   /* Actual Power OFF */
                    portc_img |= PC2_ROBOT_STAT_LED_N;
                }
                else {
                    robot_stat |= STAT_ACT_PWR;   /* Actual Power ON */
                    portc_img &= ~PC2_ROBOT_STAT_LED_N;
                }

                if(val & PA5_COUCH_PWR_STAT_N) {
                    couch_stat &= ~STAT_ACT_PWR;   /* Actual Power OFF */
                    portc_img |= PC3_COUCH_STAT_LED_N;
                }
                else {
                    couch_stat |= STAT_ACT_PWR;   /* Actual Power ON */
                    portc_img &= ~PC3_COUCH_STAT_LED_N;
                }

                if(val & PA6_ROBOT_SVC_STAT_N) {
                    robot_stat &= ~STAT_SVC;   /* Service Mode OFF */
                    portc_img |= PC5_ROBOT_SVC_LED_N;
                }
                else {
                    robot_stat |= STAT_SVC;   /* Service Mode ON */
                    portc_img &= ~PC5_ROBOT_SVC_LED_N;
                }

                if(val & PA7_COUCH_SVC_STAT_N) {
                    couch_stat &= ~STAT_SVC;   /* Service Mode OFF */
                    portc_img |= PC6_COUCH_SVC_LED_N;
                }
                else {
                    couch_stat |= STAT_SVC;   /* Service Mode ON */
                    portc_img &= ~PC6_COUCH_SVC_LED_N;
                }

#elif (PDU_BOARD_TYPE == HUB_BOARD)
                if(val & PB2_ROBOT_PWR_STAT_N) {
                    robot_stat &= ~STAT_ACT_PWR;   /* Actual Power OFF */
                    portc_img |= PC2_ROBOT_STAT_LED_N;
                }
                else {
                    robot_stat |= STAT_ACT_PWR;   /* Actual Power ON */
                    portc_img &= ~PC2_ROBOT_STAT_LED_N;
                }

                if(val & PB3_COUCH_PWR_STAT_N) {
                    couch_stat &= ~STAT_ACT_PWR;   /* Actual Power OFF */
                    portc_img |= PC3_COUCH_STAT_LED_N;
                }
                else {
                    couch_stat |= STAT_ACT_PWR;   /* Actual Power ON */
                    portc_img &= ~PC3_COUCH_STAT_LED_N;
                }

                if(val & PB4_ROBOT_SVC_STAT_N) {
                    robot_stat &= ~STAT_SVC;   /* Service Mode OFF */
                    portc_img |= PC5_ROBOT_SVC_LED_N;
                }
                else {
                    robot_stat |= STAT_SVC;   /* Service Mode ON */
                    portc_img &= ~PC5_ROBOT_SVC_LED_N;
                }

                if(val & PB5_COUCH_SVC_STAT_N) {
                    couch_stat &= ~STAT_SVC;   /* Service Mode OFF */
                    portc_img |= PC6_COUCH_SVC_LED_N;
                }
                else {
                    couch_stat |= STAT_SVC;   /* Service Mode ON */
                    portc_img &= ~PC6_COUCH_SVC_LED_N;
                }

#else  // (PDU_BOARD_TYPE == PPDU_BOARD)
                if(val & PB2_ROBOT_PWR_STAT_N) {
                    robot_stat &= ~STAT_ACT_PWR;   /* Actual Power OFF */
                    portc_img |= PC2_ROBOT_STAT_LED_N;
                }
                else {
                    robot_stat |= STAT_ACT_PWR;    /* Actual Power ON */
                    portc_img &= ~PC2_ROBOT_STAT_LED_N;
                }

                if(val & PB3_COUCH_PWR_STAT_N) {
                    couch_stat &= ~STAT_ACT_PWR;  /* Actual Power OFF */
                    portc_img |= PC3_COUCH_STAT_LED_N;
                }
                else {
                    couch_stat |= STAT_ACT_PWR;    /* Actual Power ON */
                    portc_img &= ~PC3_COUCH_STAT_LED_N;
                }

                if(val & PB4_ROBOT_SVC_STAT_N) {
                    robot_stat &= ~STAT_SVC;  /* Service Mode OFF */
                    portc_img |= PC4_ROBOT_SVC_LED_N;
                }
                else {
                    robot_stat |= STAT_SVC;  /* Service Mode ON */
                    portc_img &= ~PC4_ROBOT_SVC_LED_N;
                }

                if(val & PB5_COUCH_SVC_STAT_N) {
                    couch_stat &= ~STAT_SVC;  /* Service Mode OFF */
                    portc_img |= PC5_COUCH_SVC_LED_N;
                }
                else {
                    couch_stat |= STAT_SVC;    /* Service Mode ON */
                    portc_img &= ~PC5_COUCH_SVC_LED_N;
                }

                if(val & PB6_ROBOT_DIN_STAT_N) {
                    robot_stat &= ~STAT_DIN;   /* Digital Input OFF */
                    portc_img |= PC6_ROBOT_DIN_LED_N;
                }
                else {
                    robot_stat |= STAT_DIN;   /* Digital Input ON */
                    portc_img &= ~PC6_ROBOT_DIN_LED_N;
                }

                if(val & PB7_COUCH_DIN_STAT_N) {
                    couch_stat &= ~STAT_DIN;    /* Digital Input OFF */
                    portc_img |= PC7_COUCH_DIN_LED_N;
                }
                else {
                    couch_stat |= STAT_DIN;    /* Digital Input ON */
                    portc_img &= ~PC7_COUCH_DIN_LED_N;
                }
#endif
                PC_DR = portc_img;  /* set LED status */

                /* Show any changes */
                val = robot_stat ^ old_robot_stat;
                if(val && nv_pdu_verbose >= 1) {
                    if(val & STAT_ACT_PWR)
                        log_printf( "\nRobot Pwr Status: %s", str_onoff(sbuf, robot_stat & STAT_ACT_PWR));
                    if(val & STAT_SVC)
                        log_printf( "\nRobot Service Mode: %s", str_onoff(sbuf, robot_stat & STAT_SVC));
                    if(val & STAT_DIN)
                        log_printf( "\nRobot Digital In: %s", str_onoff(sbuf, robot_stat & STAT_DIN));
                    old_robot_stat = robot_stat;
                }

                val = couch_stat ^ old_couch_stat;
                if(val && nv_pdu_verbose >= 1) {
                    if(val & STAT_ACT_PWR)
                        log_printf( "\nCouch Pwr Status: %s", str_onoff(sbuf, couch_stat & STAT_ACT_PWR));
                    if(val & STAT_SVC)
                        log_printf( "\nCouch Service Mode: %s", str_onoff(sbuf, couch_stat & STAT_SVC));
                    if(val & STAT_DIN)
                        log_printf( "\nCouch Digital In: %s", str_onoff(sbuf, couch_stat & STAT_DIN));
                    old_couch_stat = couch_stat;
                }
            }
        }      

        /* Every 100msec check Session timeout timer */
        if(tclk100++ >= 10){
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
            portb_img ^= PB4_BLIP;  /* Toggle Blip */
            PB_DR = portb_img;
#elif (PDU_BOARD_TYPE == HUB_BOARD)
            portd_img ^= PD2_BLIP_TP6;  /* Toggle Blip */
            PD_DR = portd_img;
#else  // PPDU BOARD
            /* no blip */
#endif
            tclk100 = 1;
            if(pdu_session_tmr > 0){  
                pdu_session_tmr++;
                if((pdu_session_tmr >= nv_pdu_session_tmout) && (nv_pdu_session_tmout != 0)){
                    if(nv_pdu_verbose >= 1) 
                        log_printf( "\nSvr Session Timeout %u", pdu_session_tmr);
                    /* make sure all power is OFF */
                    pwr_set(prtdev, PWR_OFF_CMD, PWR_ALL_CH);
                    pdu_session_tmr = 0;
                }
            }
        }
        sleep100(1);  /* resume every 10msec */
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
        portb_img ^= PB7_BLIP;  /* toggle blip */
        PB_DR = portb_img;
#elif (PDU_BOARD_TYPE == HUB_BOARD)
        portd_img ^= PD3_BLIP_TP5;  /* Toggle Blip */
        PD_DR = portd_img;
#else  // PPDU BOARD
        porta_img ^= PA6_ST1_LED_N;  /* toggle blip */
        PA_DR = porta_img;
#endif
        tclk++;     


    } /* while(pdu_server_run) */


    /* If we are told to exit then turn OFF all power */
    if(nv_pdu_verbose >= 1) 
        log_printf( "\nSvr Shutting Down PWR Update Task");
#if (PDU_BOARD_TYPE == ZILOG_BOARD)
    portc_img |= PC4_COMM_LED_N;  /* OFF */
    PC_DR = portc_img;  /* set LED status */
#else  // HUB BOARD or PPDU BOARD
    porta_img |= PA5_COMM_LED_N;  /* OFF */
    PA_DR = porta_img;  /* set LED status */
#endif
    pwr_set(prtdev, PWR_OFF_CMD, PWR_ALL_CH);

    return(OK);
}    


/*
|------------------------------------------------------------------------
|  SHW_ONOFF()  -  print ON or OFF
|------------------------------------------------------------------------
*/
#if 0   // no longer used
void shw_onoff(DID prtdev, int on)
{
    if(on)
        dev_printf(prtdev, "ON  ");
    else
        dev_printf(prtdev, "OFF ");
}
#endif

/*
|------------------------------------------------------------------------
|  STR_ONOFF()  -  return "ON" or "OFF" string
|------------------------------------------------------------------------
*/
char *str_onoff(char *buf, int on){
    if(on)
        strcpy(buf, "ON  ");
    else
        strcpy(buf, "OFF ");
    return(buf);
}  


#endif  // ENB_PDU_SERVER

/* end PDU_SVR.C */

