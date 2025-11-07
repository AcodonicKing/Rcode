#ifndef RCODE_H
#define RCODE_H

namespace rcode{
    int32_t integer = 0;
    uint8_t counter = 8;
    bool character(uint8_t c){
        if (c == 'R'){
            integer = 0;
            return false;
        }
        if ((c >= 's') || ((c < 'a') && (c > '9'))) {
            return true;
        }
        if (c == '-') {
            integer = -integer;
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
    int32_t getWhole(){
        return integer;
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
        counter = 8;
    }
    bool allIntegerCharactersSent(){
        return counter == 8;
    }
}

#endif