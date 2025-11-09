cdef class RCode:
    cdef public int integer
    cdef public int fraction
    cdef public unsigned int divisor
    cdef public unsigned char counter
    def __cinit__(self):
        self.integer = 0
        self.fraction = 0
        self.divisor = 0
        self.counter = 17
    def character(self, unsigned char c):
        if c == ord('R'):
            self.integer = 0
            self.fraction = 0
            self.divisor = 0
            return False
        if (c >= ord('s')) or ((c < ord('a')) and (c > ord('9'))):
            return True
        if c == ord('-'):
            self.integer = -self.integer
            self.fraction = -self.fraction
            return False
        if c == ord('.'):
            self.divisor = 1
            return False
        if c == ord('/'):
            self.divisor = self.integer
            self.integer = 0
            return False
        if self.divisor > 0:
            if c >= ord('q'):
                c -= ord('q')
                self.fraction <<= 1
                self.divisor <<= 1
            elif c >= ord('a'):
                c -= ord('a')
                self.fraction <<= 4
                self.divisor <<= 4
            elif c >= ord('0'):
                c -= ord('0')
                self.fraction *= 10
                self.divisor *= 10
            else:
                return True
            self.fraction += c
            return False
        if c >= ord('q'):
            c -= ord('q')
            self.integer <<= 1
        elif c >= ord('a'):
            c -= ord('a')
            self.integer <<= 4
        elif c >= ord('0'):
            c -= ord('0')
            self.integer *= 10
        else:
            return True
        self.integer += c
        return False
    def getFraction(self):
        if self.divisor == 0:
            return 0.0
        return self.fraction / float(self.divisor)
    def getFloat(self):
        cdef float f = self.getFraction()
        f += self.integer
        return f
    def getWhole(self):
        cdef int i = self.integer
        i += int(self.getFraction())
        return i
    def abs(self, int i):
        return -i if i < 0 else i
    def getFloatHexCharacter(self, int inte, int frac):
        self.counter -= 1
        cdef unsigned char co = self.counter
        if self.counter == 0:
            self.counter = 17
        cdef int i

        if co > 8:
            i = self.abs(inte)
            co -= 9
        elif co == 8:
            return ord('.')
        elif co == 0:
            return ord('-') if inte < 0 else ord(' ')
        else:
            i = self.abs(frac)
            co -= 1
        cdef unsigned char v = (i >> (co << 2)) & 0x0F
        v += ord('a')
        return v
    def getFloatHexCharacterRCode(self):
        return self.getFloatHexCharacter(self.integer, self.fraction)
    def setFloatFrac(self, float v):
        self.counter = 17
        cdef int inte = int(v)
        v -= inte
        v *= 0x10000000
        return int(v)
    def setFloat(self, float v):
        self.counter = 17
        self.integer = int(v)
        v -= self.integer
        if v < 0:
            v = -v
        self.divisor = 0x10000000
        v *= self.divisor
        self.fraction = int(v)
    def setFloatRCode(self):
        self.setFloat(self.getFloat())
    def allFloatCharactersSent(self):
        return self.counter == 17
    def getIntegerHexCharacter(self, int i):
        self.counter -= 1
        cdef unsigned char v = (i >> (self.counter << 2)) & 0x0F
        v += ord('a')
        if self.counter == 0:
            self.counter = 8
        return v
    def getSIntegerHexCharacter(self, int i):
        if self.counter == 0:
            self.counter = 8
            return ord('-') if i < 0 else ord(' ')
        self.counter -= 1
        cdef unsigned int v = i
        if i < 0:
            v = -i
        v = (v >> (self.counter << 2)) & 0x0F
        v += ord('a')
        return v
    def getIntegerHexCharacterRCode(self):
        return self.getIntegerHexCharacter(self.integer)
    def getSIntegerHexCharacterRCode(self):
        return self.getSIntegerHexCharacter(self.integer)
    def setInteger(self, int v):
        self.integer = v
        self.fraction = 0
        self.divisor = 0
        self.counter = 8
    def setIntegerRCode(self):
        self.setInteger(self.getWhole())
    def setIntegerExternal(self):
        self.counter = 8
    def allIntegerCharactersSent(self):
        return self.counter == 8
    

cdef class PyRCode:
    cdef public RCode RCode
    cdef public dict functions

    def __cinit__(self):
        self.RCode = RCode()
        self.functions = {}

    def receive(self, str char):
        """Receive a single character and execute mapped function if valid."""
        if self.RCode.character(ord(char)):
            func = self.functions.get(char, None)
            if func is not None:
                func(self.RCode)

    def receiveString(self, str stri):
        """Process a string character-by-character."""
        cdef Py_ssize_t i, n = len(stri)
        for i in range(n):
            self.receive(stri[i])

    def sendIFunction(self, int value, str char):
        """Send integer function encoding."""
        cdef int ivalue = int(value)
        cdef str vl = "R"

        self.RCode.setInteger(ivalue)
        vl += chr(self.RCode.getSIntegerHexCharacter(ivalue))

        while not self.RCode.allIntegerCharactersSent():
            vl += chr(self.RCode.getSIntegerHexCharacter(ivalue))

        vl += char
        return vl

    def sendFFunction(self, float value, str char):
        """Send float function encoding."""
        cdef str vl = "R"

        cdef int frac = self.RCode.setFloatFrac(float(value))
        cdef int inte = int(value)
        vl += chr(self.RCode.getFloatHexCharacter(inte, frac))

        while not self.RCode.allFloatCharactersSent():
            vl += chr(self.RCode.getFloatHexCharacter(inte, frac))

        vl += char
        return vl

    def addFunction(self, str char, func):
        """Register a function for a given character."""
        self.functions[char] = func
    
