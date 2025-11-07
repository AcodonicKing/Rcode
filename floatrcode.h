#ifndef RCODE_H
#define RCODE_H

namespace rcode{
    int32_t integer = 0;
    int32_t fraction = 0;
    uint32_t divisor = 0;
    uint8_t counter = 17;
    bool character(uint8_t c){
        if (c == 'R'){
            integer = 0;
            fraction = 0;
            divisor = 0;
            return false;
        }
        if ((c >= 's') || ((c < 'a') && (c > '9'))) {
            return true;
        }
        if (c == '-') {
            integer = -integer;
            fraction = -fraction;
            return false;
        }
        if (c == '.') {
            divisor = 1;
            return false;
        }
        if (c == '/') {
            divisor = integer;
            integer = 0;
            return false;
        }
        if(divisor > 0){
            if (c >= 'q') {
                c -= 'q';
                fraction <<= 1;
                divisor <<= 1;
            } else if (c >= 'a') {
                c -= 'a';
                fraction <<= 4;
                divisor <<= 4;
            } else if(c >= 0) {
                c -= '0';
                fraction *= 10;
                divisor *= 10;
            } else {
                return true;
            }
            fraction += c;
            return false;
        }
        if (c >= 'q') {
            c -= 'q';
            integer <<= 1;
        } else if (c >= 'a') {
            c -= 'a';
            integer <<= 4;
        } else if(c >= 0) {
            c -= '0';
            integer *= 10;
        } else {
            return true;
        }
        integer += c;
        return false;
    }
    float getFraction(){
        if(divisor == 0){return 0;}
        float f = fraction;
        f /= divisor;
        return f;
    }
    float getFloat(){
        return getFraction() + integer;
    }
    int32_t getWhole(){
        return (int32_t)(getFloat());
    }
    int32_t abs(int32_t v){
        if(v < 0){
            return -v;
        }
        return v;
    }
    
    
    uint8_t getFloatHexCharacter(int32_t inte, int32_t frac){
        //IIIIIIII.FFFFFFFS
        // FEDCBA9876543210
        counter--;
        uint8_t co = counter;
        if(counter == 0){counter = 17;}
        int32_t i;
        
        if(co > 8){
            i = abs(inte);
            co -= 9;
        } else if (co == 8){
            return '.';
        } else if (co == 0){
            if (inte < 0)
                return '-';
            return ' ';
        } else {
            i = abs(frac);
            co -= 1;
        }
        uint8_t v = (i >> (co << 2)) & 0x0F;
        v += 'a';
        return v;
    }
    uint8_t getFloatHexCharacter(){
        return getFloatHexCharacter(integer, fraction);
    }
    int32_t setFloatFrac(float v){
        counter = 17;
        int32_t inte = (int32_t)v;
        v -= inte;
        v *= 0x10000000;
        return (int32_t)v;
    }
    void setFloat(float v){
        counter = 17;
        integer = (int32_t)v;
        v -= integer;
        if(v < 0)
            v = -v;
        divisor = 0x10000000;
        v *= divisor;
        fraction = (int32_t)v;
    }
    void setFloat(){
        setFloat(getFloat());
    }
    bool allFloatCharactersSent(){
        return counter == 17;
    }
    
    
    uint8_t getIntegerHexCharacter(int32_t i){
        counter--;
        uint8_t v = (i >> (counter << 2)) & 0x0F;
        v += 'a';
        if(counter == 0){counter = 8;}
        return v;
    }
    uint8_t getSIntegerHexCharacter(int32_t i){
        if(counter == 0){
            counter = 8;
            if (i < 0)
                return '-';
            return ' ';
        }
        counter--;
        uint32_t v = i;
        if (i < 0)
            v = -i;
        v = (v >> (counter << 2)) & 0x0F;
        v += 'a';
        return v;
    }
    uint8_t getIntegerHexCharacter(){
        return getIntegerHexCharacter(integer);
    }
    uint8_t getSIntegerHexCharacter(){
        return getSIntegerHexCharacter(integer);
    }
    void setInteger(){
        counter = 8;
    }
    void setInteger(int32_t v){
        integer = v;
        fraction = 0;
        divisor = 0;
        counter = 8;
    }
    bool allIntegerCharactersSent(){
        return counter == 8;
    }
}

#endif
