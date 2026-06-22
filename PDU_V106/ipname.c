/*
|======================================================================================
|   IPNAME  -  IP NAME Shell Commands
|
|   This file contails Aux shell commands:
|
|   ip2name:  use DNS to resolve name of IP addr
|   name2ip:  use DNS to resolve IP of name
|
|======================================================================================
*/


#include <kernel.h>
#include <shell.h>
#include <stdio.h>
#include <network.h>
#include "conutil.h"      //console routines



/*
|------------------------------------------------------------------------
|   X_IP2NAME_CMD()  -  IP to Name command
|------------------------------------------------------------------------
*/
COMMAND  x_ip2name_cmd(
    struct shvars *   Shl,
    DID     stdin,
    DID     prtdev,
    DID     stderr,
    WORD    nargs,
    char *   args[]
)
{

    char name[80];
    IPaddr ip;
    
    if(nargs >= 2){  /* at least one parameter */
        ip = dot2ip(args[1]);
        ip2name(ip, name);
        dev_printf(prtdev, "\nIP:%s  Name:%s\n", args[1], name); 
    }
    else {  /* Show help */
        dev_printf(prtdev, "\nUsage:  ip2name  <ip.dot.addr>   \n");
    }
    return(OK);
}


/*
|------------------------------------------------------------------------
|   X_NAME2IP_CMD()  -  NAME to IP command
|------------------------------------------------------------------------
*/
COMMAND  x_name2ip_cmd(
    struct shvars *   Shl,
    DID     stdin,
    DID     prtdev,
    DID     stderr,
    WORD    nargs,
    char *   args[]
)
{
    char ipdot[80];
    IPaddr ip;
    
    if(nargs >= 2){  /* at least one parameter */
        ip = name2ip(args[1]);
        if(ip == SYSERR)
            dev_printf(prtdev, "\nName not resolved\n");
        else
            dev_printf(prtdev, "\nName:%s IP:%s\n", args[1], ip2dot(ipdot, ip)); 
    }
    else {  /* Show help */
        dev_printf(prtdev, "\nUsage:  name2ip  <domain name>   \n");
    }
    return(OK);
}

/*
|------------------------------------------------------------------------
|   IPNAME_CMD_SETUP()  -  add IP Name commands to shell menu
|------------------------------------------------------------------------
*/
struct cmdent  IPName_Cmds[2] =
{
    {
       "ip2name",      /* Name of command */
       TRUE,           /* run as BuiltIn cmd (only choice) */
       x_ip2name_cmd,  /* name of cmd function */
       NULL,           /* Next cmd in list (only one, so NULL) */
    },
    {
       "name2ip",      /* Name of command */
       TRUE,           /* run as BuiltIn cmd (only choice) */
       x_name2ip_cmd,  /* name of cmd function */
       NULL,           /* Next cmd in list (only one, so NULL) */
    },
};

void  ipname_add_cmds(void)
{
    shell_add_commands(IPName_Cmds, 2);   /* add cmd to shell */
//    kprintf("\nIP Name cmds added to shell");
}

/* end ipname.c */
