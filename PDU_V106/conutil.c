/*
|===========================================================================
|   CONUTIL.C  -  utility routines for console device
|
|   These routines allow standard input/output to a specified console 
|   device.   For example the serial port or telnet.
|
|   Functions included here:
|     DEV_GETS() - input string from device
|     DEV_PUTC()  -  send character to device
|     DEV_PUTS()  -  send string to device
|     DEV_PRINTF()  -  Print formatted string to device
|     DEV_SCANF()  -  enter formatted values from device
|     LOG_PRINTF()  -  Print formatted string to Console also Telnet
|
|===========================================================================
*/

#include <kernel.h>
#include <shell.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <format.h>
#include <stddef.h>
#include <network.h>
#include "pdu.h"          //project globals
#include "conutil.h"     

/*
|--------------------------------------------------------------
|  DEV_GETS() - input string from device
|
|  This routine replaces the standard library version of gets().
|  This version will abort on any <ESC> or <Cntrl-X> key and
|  will leave an <ESC> character in the first string position.
|  (must type <Enter> after <ESC> on console)
|
|  pass:  dev = device DID, typically stdin from shell.
|
|   Note:  Keyboard inputs are line buffered and require <Enter> key
|          before any keys are processed.  Single keystrokes are not
|          accessible.
|--------------------------------------------------------------
*/
char *dev_gets(DID dev, char *s, WORD mxlen)
{
    char c;
    char *ps;

    /* note: Assume console device handles echo and basic formatting */

    ps = s;   /* mark beginning of string */
    while(1){
        c = getc(dev);  /* with echo */
        if(c == (char)'\n'){   /* Enter key */
            /* quit, but don't store \n in buff */
            break;
        }
        else if(c == ESC){  /* abort on <ESC> */
            /* don't echo ESC */
            s = ps;  /* dump any char's so far */
            *s++ = ESC;  /* return just ESC in buffer */
            break;
        }
        else if((c == CNTL_C)||(c == CNTL_X)){
            s = ps;
            *s++ = ESC;  /* return same as <ESC> */
            break;
        }
        else if(c == CNTL_E){  /* Go back */
            s = ps;
            *s++ = CNTL_E;  
            break;
        }
        else if(c == (char)'\b'){  /* BKSP */
            if(s > ps){  /* any char in string? */
                s--;
            }
            else{   /* return with just <BKSP> in buffer */
                s = ps;
                *s++ = c;
                break;
            }
        }
        else if((s-ps) >= mxlen) {   /* stop when full */
            break;
        }
        else{
            *s++ = c;
        }
    }

    while(c != (char)'\n')  /* suck up remainder of line */
        c = getc(dev);

    *s = '\0';
    return(s);
}


/*
|------------------------------------------------------------------------
|   DEV_PUTC()  -  send character to device
|------------------------------------------------------------------------
*/
int dev_putc(DID dev, char c)
{
    return(putc(dev, c));
}


/*
|------------------------------------------------------------------------
|   DEV_PUTS()  -  send string to device
|------------------------------------------------------------------------
*/
int dev_puts(DID dev, char *s)
{
/* note: only allow one task at a time to use puts() - avoids intermixing printouts */
#if (PDU_BOARD_TYPE == HUB_BOARD)
//    porta_img &= ~PA6_ST1_LED_N;  /* LED ON while printing */
//    PA_DR = porta_img;
#endif

#if ZTP_134  
    KE_SemAcquire(dev_puts_sid);
#endif
    while(*s)
        putc(dev, *s++);
#if ZTP_134
    KE_SemRelease(dev_puts_sid);
#endif
#if (PDU_BOARD_TYPE == HUB_BOARD)
//    porta_img |= PA6_ST1_LED_N;  /* LED ON while printing */
//    PA_DR = porta_img;
#endif
    return(0);
}


/*
|------------------------------------------------------------------------
|   DEV_PRINTF()  -  Print formatted string to device
|------------------------------------------------------------------------
*/
int dev_printf(DID dev, const char *fmt, ...)
{
    va_list  argptr;
    int cnt;
    char prtbuf[80];

    va_start(argptr, fmt);
    cnt = vsprintf(prtbuf, fmt, argptr);
    va_end(argptr);
    dev_puts(dev, prtbuf);
    return(cnt);
}


/*
|------------------------------------------------------------------------
|   DEV_SCANF()  -  enter formatted values from device
|
|   Note:  %i format requires use of patched versions of
|          library functions:  USCAN.C and STRTOL.C.
|------------------------------------------------------------------------
*/
int  dev_scanf(DID dev, const char *fmt, ...)
{
    va_list   argptr;
    int cnt;
    char sbuf[80];

    dev_gets(dev, sbuf, 80);
    if(sbuf[0] == (char)'\0')  /* no data entered */
        return(0);
    else if(sbuf[0] == ESC){
        dev_printf(dev, "\r<Esc>");    /* Note: assume output and input are same device */
        return(-1);
    }
    else{
        va_start(argptr, fmt);
        cnt = _u_scan(sbuf, fmt, argptr);
        va_end(argptr);
        if(cnt == -1)  // null buffer string?
            cnt = 0;
    }
    return(cnt);
}


/*
|------------------------------------------------------------------------
|   DEV_GETHEX()  -  enter HEX value from device
|------------------------------------------------------------------------
*/
#if 0   /* not currently used - use dev_scanf() instead */
int dev_gethex(DID dev, int *val)
{
    char sbuf[80];

    dev_gets(dev, sbuf, 80);
    if(sbuf[0] == (char)'\0')  /* no data entered */
        return(0);
    if(sbuf[0] == ESC){
        dev_printf(dev, "\r<Esc>");
        return(-1);
    }
    *val = (int)strtol(sbuf, NULL, 16);  /* always attempt HEX conversion */
    return(1);
}
#endif

/*
|------------------------------------------------------------------------
|   DEV_GETINT()  -  enter Integer value from device
|                   supports  '0x' for hex, '0' for octal else decimal
|------------------------------------------------------------------------
*/
#if 0   /* not currently used - use dev_scanf() instead */
int dev_getint(DID dev, int *val)
{
    char sbuf[80];

    dev_gets(dev, sbuf, 80);
    if(sbuf[0] == (char)'\0')  /* no data entered */
        return(0);
    if(sbuf[0] == ESC){
        dev_printf(dev, "\r<Esc>");
        return(-1);
    }
    /* radix 0 means look for HEX or DEC or Octal */
    *val = (int)strtol(sbuf, NULL, 0);
    return(1);
}
#endif

/*
|  dummy getchar() is needed if scanf() or derivatives are used, otherwise
|  non-supported UART routines will be linked in.
*/
int getchar(void)
{
    return(0);
}

#if 0
int putchar(void)
{
    return(0);
}
#endif

/*
|------------------------------------------------------------------------
|   LOG_PRINTF()  -  Print formatted string to Console also Telnet
|------------------------------------------------------------------------
*/
int log_printf(const char *fmt, ...)
{
    va_list  argptr;
    int cnt;
    char prtbuf[80];

    va_start(argptr, fmt);
    cnt = vsprintf(prtbuf, fmt, argptr);
    va_end(argptr);
    /* Show on normal CONSOLE (normally SERIAL0) */
    dev_puts(CONSOLE, prtbuf);
    /* If TELNET session is open, then show there as well */
    if(telnet_open)
        dev_puts(telnet_dev, prtbuf);
    return(cnt);
}



/* end CONUTIL.C */
