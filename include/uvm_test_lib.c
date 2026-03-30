#ifndef _UVM_TEST_LIB_C_
#define _UVM_TEST_LIB_C_
#include "uvm_test_lib.h"

void putuvm() {
    *(volatile unsigned char *)DISPLAY_SHARE_BASE = 0x5a;
} 

void getuvm() {
    int tmp=0;
    int tmp1=0;
    int tmp2=0;
    int tmp3=0;
    int tmp4=0;
    while(1){
        tmp = *(volatile unsigned char *) (UVM_C_MESSAGE );
        if(tmp == 0xa5) break;
        for(int i=0; i<20; i++);
    }
    //tmp = *(volatile unsigned char *)(DISPLAY_SHARE_BASE-3);
    //printf_test("getuvm tmp = %0x \n",tmp);	
    *(volatile unsigned char *) (UVM_C_MESSAGE) = 0x0;
} 

void sim_start() {
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_START;
    ITM_SendChar(TEST_START);

} 

void sim_pass() {
    for(int i=0; i<100; i++);
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_PASS;
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_QUIT;
    ITM_SendChar(TEST_PASS);
    
} 

void sim_fail() {
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_FAIL;
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_QUIT;
    ITM_SendChar(TEST_FAIL);
    
} 

void sim_finish() {
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_FINISH;
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = TEST_QUIT;
    ITM_SendChar(TEST_FINISH);
    ITM_SendChar(TEST_QUIT);
}

// print_test - print any size constant array of characters to the LED driver
//           - faster than printf_test but less robust
void print_test(char string_val []) {
    int i;
    for(i=0;string_val[i] != '\0';i++) {
        //*(volatile unsigned char *)DISPLAY_SHARE_BASE = string_val[i];
        ITM_SendChar(string_val[i]);
        
    }
} // void print_test()



static void sprintf_putch(int ch, void** data)
{
    char** pstr = (char**)data;
    **pstr = ch;
    (*pstr)++;
}

int putchar(int ch)
{
    //*(volatile unsigned char *)DISPLAY_SHARE_BASE = ch;
    ITM_SendChar((char)ch);
    
}

static unsigned long getuint(va_list *ap, int lflag)
{
    if (lflag)
        return va_arg(*ap, unsigned long);
    else
        return va_arg(*ap, unsigned int);
}

static long getint(va_list *ap, int lflag)
{
    if (lflag)
        return va_arg(*ap, long);
    else
        return va_arg(*ap, int);
}

static inline void printnum(void (*putch)(int, void**), void **putdat,
        uint64_t num, unsigned base, int width, int padc)
{
    unsigned digs[sizeof(num)*8];
    int pos = 0;

    while (1)
    {
        digs[pos++] = num % base;
        if (num < base)
            break;
        num /= base;
    }

    while (width-- > pos)
        putch(padc, putdat);

    while (pos-- > 0)
        putch(digs[pos] + (digs[pos] >= 10 ? 'a' - 10 : '0'), putdat);
}

static inline void print_double(void (*putch)(int, void**), void **putdat,
        double num, int width, int prec)
{
    union {
        double d;
        uint64_t u;
    } u;
    u.d = num;

    if (u.u & (1ULL << 63)) {
        putch('-', putdat);
        u.u &= ~(1ULL << 63);
    }

    for (int i = 0; i < prec; i++)
        u.d *= 10;

    char buf[32], *pbuf = buf;
    printnum(sprintf_putch, (void**)&pbuf, (uint64_t)u.d, 10, 0, 0);
    if (prec > 0) {
        for (int i = 0; i < prec; i++) {
            pbuf[-i] = pbuf[-i-1];
        }
        pbuf[-prec] = '.';
        pbuf++;
    }

    for (char* p = buf; p < pbuf; p++)
        putch(*p, putdat);
}

static void vprintfmt(void (*putch)(int, void**), void **putdat, const char *fmt, va_list ap)
{
    register const char* p;
    const char* last_fmt;
    register int ch, err;
    unsigned long num;
    int base, lflag, width, precision, altflag;
    char padc;

    while (1) {
        while ((ch = *(unsigned char *) fmt) != '%') {
            if (ch == '\0')
                return;
            fmt++;
            putch(ch, putdat);
        }
        fmt++;

        // Process a %-escape sequence
        last_fmt = fmt;
        padc = ' ';
        width = -1;
        precision = -1;
        lflag = 0;
        altflag = 0;
reswitch:
        switch (ch = *(unsigned char *) fmt++) {

            // flag to pad on the right
            case '-':
                padc = '-';
                goto reswitch;

                // flag to pad with 0's instead of spaces
            case '0':
                padc = '0';
                goto reswitch;

                // width field
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                for (precision = 0; ; ++fmt) {
                    precision = precision * 10 + ch - '0';
                    ch = *fmt;
                    if (ch < '0' || ch > '9')
                        break;
                }
                goto process_precision;

            case '*':
                precision = va_arg(ap, int);
                goto process_precision;

            case '.':
                if (width < 0)
                    width = 0;
                goto reswitch;

            case '#':
                altflag = 1;
                goto reswitch;

process_precision:
                if (width < 0)
                    width = precision, precision = -1;
                goto reswitch;

                // long flag
            case 'l':
                if (lflag)
                    goto bad;
                goto reswitch;

                // character
            case 'c':
                putch(va_arg(ap, int), putdat);
                break;

                // double
            //case 'f':
            //    print_double(putch, putdat, va_arg(ap, double), width, precision);
            //    break;

                // string
            case 's':
                if ((p = va_arg(ap, char *)) == NULL)
                    p = "(null)";
                if (width > 0 && padc != '-')
                    for (width -= strnlen(p, precision); width > 0; width--)
                        putch(padc, putdat);
                for (; (ch = *p) != '\0' && (precision < 0 || --precision >= 0); width--) {
                    putch(ch, putdat);
                    p++;
                }
                for (; width > 0; width--)
                    putch(' ', putdat);
                break;

                // (signed) decimal
            case 'd':
                num = getint(&ap, lflag);
                if ((long) num < 0) {
                    putch('-', putdat);
                    num = -(long) num;
                }
                base = 10;
                goto signed_number;

                // unsigned decimal
            case 'u':
                base = 10;
                goto unsigned_number;

                // (unsigned) octal
            case 'o':
                // should do something with padding so it's always 3 octits
                base = 8;
                goto unsigned_number;

                // pointer
            case 'p':
                lflag = 1;
                putch('0', putdat);
                putch('x', putdat);
                /* fall through to 'x' */

                // (unsigned) hexadecimal
            case 'x':
                base = 16;
unsigned_number:
                num = getuint(&ap, lflag);
signed_number:
                printnum(putch, putdat, num, base, width, padc);
                break;

                // escaped '%' character
            case '%':
                putch(ch, putdat);
                break;

                // unrecognized escape sequence - just print it literally
            default:
bad:
                putch('%', putdat);
                fmt = last_fmt;
                break;
        }
    }
}

void printint(const int dec){
    if(dec==0)
    {
            return;
    }
    printint(dec/10);
    putchar((char)(dec%10+'0'));
}



void print_float(const float flt){
    int tmpint = (int)flt;
    float tmpflt = flt - tmpint;
    int fmsb;
    if(tmpint==0)
        putchar('0');
    else
        printint(tmpint);
    putchar('.');
    for(int i=0;i<6;i++){
        fmsb = tmpflt*10;
        if(fmsb==0)
           putchar('0');
        else
           printint(fmsb);
        tmpflt = tmpflt*10-fmsb;
    }
    putchar('\n');
}

void printf_test(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    vprintfmt((void *)putchar, 0, fmt, ap);

    va_end(ap);
}


void uvm_test_index(u16 index){
    char temp[] = "testindex start 0\n";
    temp[16] = index+48;
    print_test(temp);
}

void uvm_error_index(u16 index){
    char temp[] = "testindex fail  0\n";
    temp[16] = index+48;
    print_test(temp);       
    sim_fail();
}


void uvm_exit_test(void){
    sim_finish();
}

void read_check(u32 addr, u32 expect, u32 mask)
{
  u32 rdata = READ(addr);
  if((rdata&mask) != (expect&mask)) {
    printf_test("Error: addr: %0x, read: %0x, expect: %0x\n", addr, rdata&mask, expect&mask);
    uvm_error_index(0x10);
  }
}

#endif

