#pragma once

// Printed serial code, for example JS-0000042-2: two letters for the product,
// seven digits, one Luhn check digit. See phase-b/serials/README.md.
namespace unitcode {
constexpr unsigned length=12, highest=9999999;
constexpr char jaeger[]="JG";
// Brick types as sent in the hello reply.
inline const char *brickPrefix(unsigned kind) {
    return kind==1 ? "JS" : kind==2 ? "RF" : kind==3 ? "RD" : "";
}
inline unsigned checkDigit(unsigned number) {
    unsigned sum=0;
    for(unsigned i=0;i<7;i++) {
        unsigned d=number%10;
        number/=10;
        if(!(i&1)) { d*=2; if(d>9) d-=9; }
        sum+=d;
    }
    return (10-sum%10)%10;
}
// Writes the code and a NUL. False, and an empty string, when there is none.
inline bool format(char (&out)[length+1], const char *prefix, unsigned number) {
    out[0]=0;
    if(!prefix || !prefix[0] || !prefix[1] || !number || number>highest) return false;
    out[0]=prefix[0]; out[1]=prefix[1]; out[2]='-';
    for(unsigned i=0,v=number;i<7;i++,v/=10) out[9-i]=char('0'+v%10);
    out[10]='-'; out[11]=char('0'+checkDigit(number)); out[12]=0;
    return true;
}
}
