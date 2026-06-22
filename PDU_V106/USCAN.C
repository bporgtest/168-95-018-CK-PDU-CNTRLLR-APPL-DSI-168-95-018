/************************************************************************/
/*                                                                      */
/*                      Copyright (C)1987-2002 by                           */
/*                          ZiLOG, Inc.                                 */
/*                                                                      */
/*                      San Jose, California                            */
/*                                                                      */
/*  3/24/05:  Modified by SWT to support %i format.                     */
/************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <ctype.h>
#include <stdarg.h>
#include <format.h>
#include <string.h>

static char * bptr;
static char buffer[90];
static struct fmt_type fmt_str;

static char prev_ch;
static int len;
static int fields;
static va_list argp;

static unsigned char ug_flag=0;

/****************************************/
/*					*/
/*	     get a character		*/
/*					*/
/****************************************/
static char get(void)
{
  ++len;
  if (bptr)
    return(*(bptr++));
  else if(ug_flag)
  {
	ug_flag=0;
	return(prev_ch);
  }
  return(prev_ch = getchar());
}

/****************************************/
/*					*/
/*	     unget a character		*/
/*					*/
/****************************************/
static void unget(void)
{
  --len;
  if (bptr)
    --bptr;
  else
  	ug_flag=1;
}

/****************************************/
/*					*/
/*	Handle pointer conversions	*/
/*					*/
/****************************************/
static int pointer(void)
{
  int i;
  char ch;
  char *bp = buffer;
  unsigned int addr;

  if (fmt_str.field_width == 0)
    fmt_str.field_width = 127;
  if ((ch = get()) == EOF)
    return(EOF);
  for (i=0;isxdigit(ch);) {
    *(bp++) = ch;
    i++;
    if (i >= fmt_str.field_width)
      break;
    if ((ch = get()) == EOF)
      return(EOF);
  }
  if (bp == buffer)
    return(fields);
  if (i < fmt_str.field_width)
    unget();
  *bp = '\0';
  addr = strtol(buffer,(void *)NULL,16);

  if (!(fmt_str.flags & FMT_FLAG_IGNORE))
    *(va_arg(argp,char **)) = (char *)addr;
  ++fields;

  return(~EOF);
}

/****************************************/
/*					*/
/*	Handle string conversions	*/
/*					*/
/****************************************/
static int string(void)
{
  int i;
  char ch;
  char *p;

  p = va_arg(argp,char *);
  if (fmt_str.field_width == 0)
    fmt_str.field_width = 127;
  do {
    if ((ch = get()) == EOF)
      return(EOF);
  } while (isspace(ch));
  unget();
  if ((ch = get()) == EOF)
    return(EOF);
  for (i=0; !isspace(ch) && ch;) {
    if (!(fmt_str.flags & FMT_FLAG_IGNORE))
      *(p++) = ch;
    i++;
    if (i >= fmt_str.field_width)
      break;
    if ((ch = get()) == EOF)
      return(EOF);
  }
  unget();
  if (!(fmt_str.flags & FMT_FLAG_IGNORE)) {
    *p = '\0';
    va_arg(argp,char *);
  }
  ++fields;
  return(~EOF);
}

/****************************************/
/*					*/
/*	Handle character conversions	*/
/*					*/
/****************************************/
static int character(void)
{
  int i;
  char ch;
  char *p;

  p = va_arg(argp,char *);
  if (fmt_str.field_width == 0)
    fmt_str.field_width = 1;
  for (i=0;i<fmt_str.field_width;++i) {
    if (!(fmt_str.flags & FMT_FLAG_IGNORE)) {
      if ((ch = get()) == EOF)
        return(EOF);
      *(p++) = ch;
    }
    else {
      if ((ch = get()) == EOF)
        return(EOF);
    }
  }
  if (!(fmt_str.flags & FMT_FLAG_IGNORE))
    va_arg(argp,char *);
  ++fields;
  return(~EOF);
}

/****************************************/
/*					*/
/*	Floating point conversions	*/
/*					*/
/****************************************/
static int fpoint(void)
{
  int i;
  char ch;
  char *bp = buffer;
  double dval;

  if (fmt_str.field_width == 0)
    fmt_str.field_width = 127;
  do {
    if ((ch = get()) == EOF)
      return(EOF);
  } while (isspace(ch));
  unget();
  if ((ch = get()) == EOF)
    return(EOF);
  for (i=0; (isdigit(ch) ||
	       ch == '.' ||
	       ch == '+' ||
	       ch == '-' ||
	       ch == 'E' ||
	       ch == 'e') ;) {
    *(bp++) = ch;
    i++;
    if (i >= fmt_str.field_width)
      break;
    if ((ch = get()) == EOF)
      return(EOF);
  }
  if (bp == buffer)
    return(fields);
  if (i < fmt_str.field_width)
    unget();
  *bp = '\0';
  dval = strtod(buffer,(void *)NULL);

  if (!(fmt_str.flags & FMT_FLAG_IGNORE)) {
    if (fmt_str.size == 'l')
      *(va_arg(argp,double *)) = dval;
    else if (fmt_str.size == 'L')
      *(va_arg(argp,long double *)) = dval;
    else
       *(va_arg(argp,float *)) = dval;
  }
  ++fields;

  return(~EOF);
}

/****************************************/
/*					*/
/*	Handle scalar conversions	*/
/*					*/
/****************************************/
static int scalar(int radix)
{
  int i;
  char ch;
  char *bp = buffer;
  long val;

  if (fmt_str.field_width == 0)
    fmt_str.field_width = 127;
  do {
    if ((ch = get()) == EOF)
      return(EOF);
  } while (isspace(ch));
  unget();
  if ((ch = get()) == EOF)
    return(EOF);
  for (i=0;
       radix == 10 && isdigit(ch) ||
	   radix == 16 && isxdigit(ch) ||
	   radix == 8 && ch >= '0' && ch <= '7' ||
       /* 3/24/05: Added following line to support %i format */
       radix == 0 && (isxdigit(ch) || ch == 'x' || ch == 'X') ||
	   ch == '-' ||
	   ch == '+';) {
    *(bp++) = ch;
    i++;
    if (i >= fmt_str.field_width)
      break;
    if ((ch = get()) == EOF)
      return(EOF);
  }
  if (bp == buffer)
    return(fields);
  if (i < fmt_str.field_width)
    unget();
  *bp = '\0';
  val = strtol(buffer,(void *)NULL,radix);

  if (!(fmt_str.flags & FMT_FLAG_IGNORE)) {
    if (fmt_str.size == 'h')
      *(va_arg(argp,short *)) = val;
    else if (fmt_str.size == 'l' || fmt_str.size == 'L')
      *(va_arg(argp,long *)) = val;
    else
      *(va_arg(argp,int *)) = val;
  }
  ++fields;

  return(~EOF);
}

/****************************************/
/*					*/
/*	  Handle set conversions	*/
/*					*/
/****************************************/
static int set(void)
{
  char *p2;
  int i;
  char neg,ch;
  char *p;

  p = va_arg(argp,char *);
  if (neg = (*fmt_str.set_begin++ == '^'))
    fmt_str.set_begin++;
  if (fmt_str.field_width == 0)
    fmt_str.field_width = 127;
  for (i=0;i<fmt_str.field_width;++i) {
    if ((ch = get()) == EOF)
      return(EOF);
    if (neg) {
      for(p2 = fmt_str.set_begin;p2 < fmt_str.set_end;++p2)
        if (*p2 == ch)
          goto out;
      if (!(fmt_str.flags & FMT_FLAG_IGNORE))
        *(p++) = ch;
    }
    else {
      for (p2 = fmt_str.set_begin;p2 < fmt_str.set_end;++p2)
        if (*p2 == ch) {
          if (!(fmt_str.flags & FMT_FLAG_IGNORE))
	    *(p++) = ch;
	  break;
	}
    }
  }

out:;
  if (i < fmt_str.field_width)
    unget();
  if (!(fmt_str.flags & FMT_FLAG_IGNORE))
    *p = '\0';
  return(~EOF);
}

/*************************************************
*
* _u_scan - scan formated string from a file or string
*
* Inputs:
*	src - NULL = input from keyboard, else input from string
*       fmt - format string
*	argp - argument list pointer
*
* Returns:
*	Number of characters transmitted, or
*	-1 if an error occured.
*
*************************************************/
int _u_scan(char *src,char *fmt,va_list ap)
{
  char *bp;
  int i;
  int ch;

  argp = ap;
  fields = 0;
  len = 0;
  prev_ch = 0;
  bptr = src;

  while (*fmt) {
    fmt = _u_sscan(fmt,&fmt_str);
    if (fmt_str.status == FMT_ERR)
      return(fields);
    else if (fmt_str.status == FMT_PASS_THRU) {
      if ((ch = get()) == EOF)
	return(EOF);
      if (ch && ch != fmt_str.chr)
	return(fields);
    }
    else if (fmt_str.flags & FMT_FLAG_SET) {
      if (set() == EOF)
	return(EOF);
      if (!(fmt_str.flags & FMT_FLAG_IGNORE))
        va_arg(argp,char *);
    }
    else {
      bp = buffer;
      switch (fmt_str.type) {
      /* 3/24/05 - Modified %i format to pass radix 0 */
   	  case 'i':
		if ((i = scalar(0)) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
	  case 'd':
	  case 'u':
		if ((i = scalar(10)) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
	  case 'x':
		if ((i = scalar(16)) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
	  case 'o':
		if ((i = scalar(8)) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
#if __FPLIB__ || 1
	  case 'f':
	  case 'e':
	  case 'g':
		if ((i = fpoint()) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
#endif
	  case 'c':
		if (character() == EOF)
		  return(EOF);
		break;
	  case 's':
		if (string() == EOF)
		  return(EOF);
		break;
	  case 'p':
		if ((i = pointer()) == EOF)
		  return(EOF);
		if (i != ~EOF)
		  return(i);
		break;
	  case 'n':
		if (!(fmt_str.flags & FMT_FLAG_IGNORE)) {
                  **(va_arg(argp,int **)) = len;
		}
		++fields;
		break;
      }
    }
  }

  return(fields);
}
