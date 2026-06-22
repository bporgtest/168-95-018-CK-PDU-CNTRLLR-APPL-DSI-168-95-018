/*
|--------------------------------------------
|  PDU_TCP.H  -  defines for TCP.C
|--------------------------------------------
*/

// *** Global Values ***
// Values defined here are owned by NV.C module and
// are "extern" to other modules.
//
#ifdef  TCP_C
  #define   _EXTRN_          // inside NV.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif

void  TCP_Cmd_setup(void);

PROCESS  tcp_client_task(
    DID  prtdev,    /* console device to print messages to */
    char *socket,    /* remote socket IP socket  ("168.192.201.11:1500") */
    WORD opts
    );

COMMAND  x_tcc_cmd(
    struct shvars *   Shl,
    DID     stdin,
    DID     stdout,
    DID     stderr,
    WORD    nargs,
    char *   args[]
);

COMMAND  x_tcs_cmd(
    struct shvars *   Shl,
    DID     stdin,
    DID     stdout,
    DID     stderr,
    WORD    nargs,
    char *   args[]
);

PROCESS  tcp_conn_task(
    DID  prtdev,        /* console device to print messages to */
    DID  tcp_conn_id,    /* ID of TCP connection opened for comm */
    WORD opts
    );

PROCESS  tcp_server_task(
    DID  prtdev,    /* console device to print messages to */
    WORD port,     /* port number */
    WORD opts
    );


#undef  _EXTRN_

/* end TCP.H */

