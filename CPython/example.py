from rcode import PyRCode

rcode = PyRCode()
def doSomething(rc):
    print(rc.getFloat())
rcode.addFunction('F', doSomething)

stri = rcode.sendFFunction(-56.29, 'F')
print(stri)
rcode.receiveString(stri)