from rcode import PyRCode

rcode = PyRCode()
def doSomething(rc):
    print(rc.integer)
rcode.addFunction('F', doSomething)

stri = rcode.sendFFunction(-56.29, 'F')
stri = "RfF"
print(stri)
rcode.receiveString(stri)