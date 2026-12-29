//              ---- debug.c ----
// this source code (making up part of initldr)
// is copyright 2006 Scott Parlane, ALL RIGHTS RESERVED
// this code is covered by the BGL (BFOS Global License)

#include "all.h"

typedef __builtin_va_list va_list;
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_end(ap)         __builtin_va_end(ap)

static int l2str(unsigned char *dest, unsigned long num,unsigned short base) {
	unsigned char j=0, i,r;
	unsigned long temp;
	unsigned char tmp;

	if(base > 16){
		base = 16;
	}
	if(num >= base){
		do {
			temp = (num%base);
			if(temp < 10){
				dest[j++] = '0' + temp; //Get the ascii code of the digit
			}else{
				dest[j++] = 'A' + (temp-10); // Get the ascii code of the letter
			}
			num = num / base;
		} while(num);
		r = j;
		dest[j--]='\0'; //Null terminate the string

		// But now dest is reversed so reverse it
		for(i=0; i<=j; --j,i++) {
			tmp = dest[i];
			dest[i] = dest[j];
			dest[j] = tmp;
		}
	}else{
		r = 1;
		if(num < 10){
			dest[j++] = '0' + num; //Get the ascii code of the digit
		}else{
			dest[j++] = 'A' + (num-10); // Get the ascii code of the letter
		}
		dest[j] = '\0';
	}
	return r;
}

static int vsprintf(char *result,const char *frmt,va_list args){
	int i=0,o=0,i2=0,v;
	char *c;
	char c2;
	while(frmt[i] != '\0'){
		if(frmt[i] != '%'){
			result[o] = frmt[i];
			i++;o++;
		}else{
			if(frmt[i+1] == 'l') i++;
			if(frmt[i+1] == 'i' || frmt[i+1] == 'd'){
				v = va_arg(args,int);
				if (v < 0) {
					result[o] = '-';
					result ++;
					v = -v;
				}
				i2 = l2str((unsigned char *)&result[o],v,10);
				o += i2;
				i += 2;
			}else if(frmt[i+1] == 'x' || frmt[i+1] == 'p'){
				v = va_arg(args,int);
				i2 = l2str((unsigned char *)&result[o],v,16);
				o += i2;
				i += 2;
			}else if(frmt[i+1] == 's'){
				i2 = 0;
				c = va_arg(args,char *);
				while(c[i2] != '\0'){
					result[o] = c[i2];
					o++; i2++;
				}
				i += 2;
			}else if(frmt[i+1] == 'c'){
				c2 = va_arg(args, int);
				result[o] = c2;
				o++; i += 2;
			}else{
				result[o] = frmt[i];
				i++;o++;
			}
		}
	}
	result[o] = '\0';
	return 0;
}

static char format[4096];

void printf(char const *string, ...){
	int i;

	va_list args;
	va_start(args, string);

	vsprintf(format, string, args);
	va_end(args);
	for(i=0;format[i]!=0; i++){
		arch_putc(format[i]);
	}
}	
