mov bx 200
mov [bx] 0

mov cx 0

fun [50] 2 30 50
mov bx 200
add [bx] ax

add cx 1
cmp cx 10
jne [4]

mov bx 200
mov ax [bx]
put
halt




















mov bx [49]
mov cx [bx+1]
mov dx [bx+2]

get
cmp ax cx
jb [53]
cmp ax dx
ja [53]

ret